#include "transport.hpp"
#include <QRandomGenerator>
#include <cstring>
#include <mbedtls/ssl.h>
#include <mbedtls/entropy.h>
#include <mbedtls/ctr_drbg.h>
#include <mbedtls/platform_util.h>

namespace dl {
QByteArray randomKey(int length){
    QByteArray key(length,0);
    for(int i=0;i<length;++i) key[i]=char(QRandomGenerator::system()->generate() & 255);
    return key;
}

struct Transport::Tls {
    QTcpSocket &io;
    Keys keys;
    bool good=false, ready=false, pairing=false;
    mbedtls_ssl_context ctx;
    mbedtls_ssl_config conf;
    mbedtls_entropy_context entropy;
    mbedtls_ctr_drbg_context rng;
    static int output(void *ptr,const unsigned char *src,size_t len) {
        auto &sock=static_cast<Tls*>(ptr)->io;
        if(sock.bytesToWrite()>256*1024) return MBEDTLS_ERR_SSL_INTERNAL_ERROR;
        auto n=sock.write(reinterpret_cast<const char*>(src),qint64(len));
        return n<=0?MBEDTLS_ERR_SSL_INTERNAL_ERROR:int(n);
    }
    static int input(void *ptr,unsigned char *dst,size_t len) {
        auto &sock=static_cast<Tls*>(ptr)->io;
        if(!sock.bytesAvailable()) return sock.state()==QTcpSocket::ConnectedState?MBEDTLS_ERR_SSL_WANT_READ:0;
        auto n=sock.read(reinterpret_cast<char*>(dst),qint64(len));
        return n<0?MBEDTLS_ERR_SSL_INTERNAL_ERROR:int(n);
    }
    static int identify(void *ptr,mbedtls_ssl_context *ctx,const unsigned char *name,size_t len) {
        auto &s=*static_cast<Tls*>(ptr);
        QByteArrayView id(reinterpret_cast<const char*>(name),qsizetype(len));
        if(id!="Dualink2"||s.pairing) return -1;
        const auto &k=s.keys.saved;
        if(k.size()!=32) return -1;
        return mbedtls_ssl_set_hs_psk(ctx,reinterpret_cast<const Byte*>(k.constData()),k.size());
    }
    Tls(QTcpSocket &sock, Keys k,bool client):io(sock),keys(std::move(k)) {
        io.setReadBufferSize(192*1024);
        io.setSocketOption(QAbstractSocket::LowDelayOption,1);
        mbedtls_ssl_init(&ctx);
        mbedtls_ssl_config_init(&conf);
        mbedtls_entropy_init(&entropy);
        mbedtls_ctr_drbg_init(&rng);
        if(mbedtls_ctr_drbg_seed(&rng,mbedtls_entropy_func,&entropy,nullptr,0) ||
           mbedtls_ssl_config_defaults(&conf,client?MBEDTLS_SSL_IS_CLIENT:MBEDTLS_SSL_IS_SERVER,
                 MBEDTLS_SSL_TRANSPORT_STREAM,MBEDTLS_SSL_PRESET_DEFAULT)) return;
        static constexpr int suites[]={MBEDTLS_TLS_PSK_WITH_AES_128_GCM_SHA256,0};
        static constexpr int setup[]={MBEDTLS_TLS_ECJPAKE_WITH_AES_128_CCM_8,0};
        pairing=!keys.temporary.isEmpty();
        if(pairing && keys.temporary.size()!=4)return;
        mbedtls_ssl_conf_ciphersuites(&conf,pairing?setup:suites);
        mbedtls_ssl_conf_min_tls_version(&conf,MBEDTLS_SSL_VERSION_TLS1_2);
        mbedtls_ssl_conf_max_tls_version(&conf,MBEDTLS_SSL_VERSION_TLS1_2);
        mbedtls_ssl_conf_rng(&conf,mbedtls_ctr_drbg_random,&rng);
        if(!pairing && client) {
            const auto &key=keys.saved;
            if(mbedtls_ssl_conf_psk(&conf,reinterpret_cast<const Byte*>(key.constData()),key.size(),
                reinterpret_cast<const Byte*>("Dualink2"),8)) return;
        } else if(!pairing) mbedtls_ssl_conf_psk_cb(&conf,identify,this);
        if(mbedtls_ssl_setup(&ctx,&conf)) return;
        if(pairing && mbedtls_ssl_set_hs_ecjpake_password(&ctx,
            reinterpret_cast<const Byte*>(keys.temporary.constData()),keys.temporary.size()))return;
        mbedtls_ssl_set_bio(&ctx,this,output,input,nullptr);
        good=true;
    }
    ~Tls(){
        mbedtls_ssl_free(&ctx); mbedtls_ssl_config_free(&conf);
        mbedtls_ctr_drbg_free(&rng); mbedtls_entropy_free(&entropy);
    }
};
Transport::Transport(QTcpSocket &s,Keys k,bool client):tls(new Tls(s,std::move(k),client)){}
Transport::~Transport()=default;
bool Transport::ok() const {return tls->good;}
bool Transport::isPairing() const {return tls->pairing;}
void Transport::fail(){tls->good=false;}
bool Transport::handshake(){
    if(!ok()) return false;
    if(!tls->ready){
        int n=mbedtls_ssl_handshake(&tls->ctx);
        if(n==MBEDTLS_ERR_SSL_WANT_READ||n==MBEDTLS_ERR_SSL_WANT_WRITE) return false;
        if(n!=0){fail();return false;}
        tls->ready=true;
    }
    return true;
}
qint64 Transport::backlog() const {return tls->io.bytesToWrite();}
bool Transport::send(Type type,const QByteArray &body){
    auto h=header(type,tx,quint32(body.size()));
    if(!ok()||!tls->ready||!valid(h,tx)||body.size()>qint64(MaxPayload)) {fail();return false;}
    ++tx;
    QByteArray payload(reinterpret_cast<const char*>(h.data()),h.size());
    payload+=body;
    for(qsizetype pos=0;pos<payload.size();){
        auto step=std::min<qsizetype>(payload.size()-pos,16384);
        auto n=mbedtls_ssl_write(&tls->ctx,reinterpret_cast<const Byte*>(payload.constData()+pos),step);
        if(n<=0) {fail();return false;}
        pos+=n;
    }
    return true;
}
std::optional<Message> Transport::read(){
    if(!ok()||!tls->ready) return {};
    for(;;){
        if(buffer.size()>=12){
            Header h;
            std::memcpy(h.data(),buffer.constData(),12);
            if(!valid(h,rx)){fail();return {};}
            int size=int(get32(h.data()+8));
            if(buffer.size()>=12+size){
                Message m{Type(h[3]),buffer.mid(12,size)};
                buffer.remove(0,12+size); ++rx;
                return m;
            }
        }
        Byte data[16384];
        auto n=mbedtls_ssl_read(&tls->ctx,data,sizeof data);
        if(n==MBEDTLS_ERR_SSL_WANT_READ||n==MBEDTLS_ERR_SSL_WANT_WRITE) return {};
        if(n<=0){fail();return {};}
        buffer.append(reinterpret_cast<const char*>(data),n);
    }
}
void Transport::close(){
    if(ok() && tls->ready){send(Type::Bye);mbedtls_ssl_close_notify(&tls->ctx);tls->io.flush();}
    fail();
}
}
