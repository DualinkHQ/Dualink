// SPDX-License-Identifier: GPL-2.0-only
#include "download.hpp"
#include <3ds.h>
#include <mbedtls/ssl.h>
#include <mbedtls/ctr_drbg.h>
#include <mbedtls/x509_crt.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <poll.h>
#include <unistd.h>
#include <sys/socket.h>
#include <cerrno>
#include <cstring>
#include <algorithm>

extern "C" const unsigned char update_roots[];
#ifdef __3DS__
extern "C" mbedtls_ms_time_t mbedtls_ms_time(){return osGetTime();}
#endif

namespace pad::download {
bool split(const std::string &url,std::string &host,std::string &path){
    if(url.compare(0,8,"https://") || url.size()>8192)return false;
    const size_t slash=url.find('/',8);
    if(slash==std::string::npos || url.find_first_of("\r\n\t #\\")!=std::string::npos ||
       url.find('\0')!=std::string::npos)return false;
    host=url.substr(8,slash-8);
    path=url.substr(slash);
    return host=="github.com" || host=="release-assets.githubusercontent.com" || host=="objects.githubusercontent.com";
}

namespace {
int entropy(void *,unsigned char *buf,size_t size){
    return R_SUCCEEDED(sslcGenerateRandomData(buf,size))?0:MBEDTLS_ERR_CTR_DRBG_ENTROPY_SOURCE_FAILED;
}
bool transient(){return errno==EWOULDBLOCK || errno==EAGAIN || errno==EINTR;}
int receive(void *ctx,unsigned char *buf,size_t size){
    const int n=recv(*static_cast<int *>(ctx),buf,size,0);
    return n>=0?n:transient()?MBEDTLS_ERR_SSL_WANT_READ:MBEDTLS_ERR_SSL_INTERNAL_ERROR;
}
int transmit(void *ctx,const unsigned char *buf,size_t size){
    const int n=send(*static_cast<int *>(ctx),buf,size,0);
    return n>=0?n:transient()?MBEDTLS_ERR_SSL_WANT_WRITE:MBEDTLS_ERR_SSL_INTERNAL_ERROR;
}

struct Session {
    int fd=-1;
    Result failure=Result::Dns;
    mbedtls_ssl_context tls;
    mbedtls_ssl_config config;
    mbedtls_ctr_drbg_context rng;
    mbedtls_x509_crt roots;
    const std::atomic<bool> &cancel;
    uint64_t started;
    explicit Session(const std::atomic<bool> &stop):cancel(stop),started(osGetTime()){
        mbedtls_ssl_init(&tls);
        mbedtls_ssl_config_init(&config);
        mbedtls_ctr_drbg_init(&rng);
        mbedtls_x509_crt_init(&roots);
    }
    ~Session(){
        mbedtls_ssl_free(&tls);
        mbedtls_ssl_config_free(&config);
        mbedtls_ctr_drbg_free(&rng);
        mbedtls_x509_crt_free(&roots);
        if(fd>=0)close(fd);
    }
    template<typename Operation> int perform(Operation op){
        const auto begin=osGetTime();
        while(!cancel && osGetTime()-begin<15000 && osGetTime()-started<180000){
            int ret=op();
            if(ret!=MBEDTLS_ERR_SSL_WANT_READ && ret!=MBEDTLS_ERR_SSL_WANT_WRITE)return ret;
            pollfd p{fd,short(ret==MBEDTLS_ERR_SSL_WANT_READ?POLLIN:POLLOUT),0};
            if(poll(&p,1,80)<0 && !transient())break;
        }
        return -1;
    }
    bool open(const std::string &host){
        addrinfo hints{},*addresses=nullptr;
        hints.ai_family=AF_INET;
        hints.ai_socktype=SOCK_STREAM;
        if(getaddrinfo(host.c_str(),nullptr,&hints,&addresses) || !addresses)return false;
        failure=Result::Tcp;
        sockaddr_in addr=*reinterpret_cast<sockaddr_in*>(addresses->ai_addr);
        freeaddrinfo(addresses);
        addr.sin_port=htons(443);
        fd=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
        if(fd<0 || fcntl(fd,F_SETFL,O_NONBLOCK)<0)return false;
        if(connect(fd,reinterpret_cast<sockaddr*>(&addr),sizeof addr)<0){
            if(errno!=EINPROGRESS && errno!=EALREADY && !transient())return false;
            pollfd p{fd,POLLOUT,0};
            while(!cancel && osGetTime()-started<10000){
                int ret=poll(&p,1,80);
                if(ret>0)break;
                if(ret<0 && !transient())return false;
            }
            if(!(p.revents&POLLOUT) || (p.revents&(POLLERR|POLLHUP)))return false;
        }
        failure=Result::Tls;
        const auto length=std::strlen(reinterpret_cast<const char *>(update_roots))+1;
        if(mbedtls_x509_crt_parse(&roots,update_roots,length)!=0 ||
           mbedtls_ctr_drbg_seed(&rng,entropy,nullptr,nullptr,0) ||
           mbedtls_ssl_config_defaults(&config,MBEDTLS_SSL_IS_CLIENT,MBEDTLS_SSL_TRANSPORT_STREAM,MBEDTLS_SSL_PRESET_DEFAULT))return false;
        static const int suites[]={MBEDTLS_TLS_ECDHE_ECDSA_WITH_AES_128_GCM_SHA256,
                                   MBEDTLS_TLS_ECDHE_RSA_WITH_AES_128_GCM_SHA256,0};
        mbedtls_ssl_conf_ciphersuites(&config,suites);
        mbedtls_ssl_conf_rng(&config,mbedtls_ctr_drbg_random,&rng);
        mbedtls_ssl_conf_ca_chain(&config,&roots,nullptr);
        mbedtls_ssl_conf_authmode(&config,MBEDTLS_SSL_VERIFY_REQUIRED);
        if(mbedtls_ssl_setup(&tls,&config) || mbedtls_ssl_set_hostname(&tls,host.c_str()))return false;
        mbedtls_ssl_set_bio(&tls,&fd,transmit,receive,nullptr);
        const int rc=perform([&]{return mbedtls_ssl_handshake(&tls);});
        const auto flags=mbedtls_ssl_get_verify_result(&tls);
        if(rc==MBEDTLS_ERR_X509_CERT_VERIFY_FAILED || (rc==0 && flags)){
            constexpr uint32_t dates=MBEDTLS_X509_BADCERT_EXPIRED|MBEDTLS_X509_BADCERT_FUTURE;
            failure=(flags&dates) && !(flags&~dates)?Result::Time:Result::Certificate;
        }
        return rc==0 && flags==0;
    }
    int read(uint8_t *dest,size_t size){
        return perform([&]{return mbedtls_ssl_read(&tls,dest,size);});
    }
};

// Only the fixed binary release files are accepted. Request uncompressed
// HTTP/1.0 responses with a known length and close at the end of each hop.
Result fetch(std::string url,uint8_t *out,size_t size,const std::atomic<bool> &cancel,std::atomic<int> &percent){
    for(int hops=0;hops<6 && !cancel;++hops){
        std::string host,path;
        if(!split(url,host,path))return Result::Failed;
        Session session(cancel);
        if(!session.open(host))return session.failure;
        const std::string req="GET "+path+" HTTP/1.0\r\nHost: "+host+
            "\r\nUser-Agent: Dualink-3DS\r\nAccept-Encoding: identity\r\nConnection: close\r\n\r\n";
        for(size_t sent=0;sent<req.size();){
            int n=session.perform([&]{return mbedtls_ssl_write(&session.tls,
                reinterpret_cast<const uint8_t*>(req.data()+sent),req.size()-sent);});
            if(n<=0)return Result::Failed;
            sent+=n;
        }
        std::string headers;
        uint8_t block[4096];
        while(headers.find("\r\n\r\n")==std::string::npos){
            const int n=session.read(block,sizeof block);
            if(n<=0 || headers.size()>24576)return Result::Failed;
            headers.append(reinterpret_cast<char*>(block),n);
        }
        const auto body=headers.find("\r\n\r\n")+4;
        const auto first=headers.find("\r\n");
        if(first<12 || headers.compare(0,7,"HTTP/1."))return Result::Failed;
        const std::string code=headers.substr(9,3);
        if(code=="404")return Result::NotFound;
        std::string location,length;
        for(size_t at=first+2;at<body-2;){
            const auto end=headers.find("\r\n",at);
            const auto colon=headers.find(':',at);
            if(colon>=end)return Result::Failed;
            auto key=headers.substr(at,colon-at);
            for(char &ch:key)if(ch>='A' && ch<='Z')ch+='a'-'A';
            size_t start=colon+1;
            while(start<end && (headers[start]==' '||headers[start]=='\t'))++start;
            if(key=="location")location=headers.substr(start,end-start);
            if(key=="content-length")length=headers.substr(start,end-start);
            at=end+2;
        }
        if(code=="301" || code=="302" || code=="303" || code=="307" || code=="308"){
            url=location;
            continue;
        }
        if(code!="200" || length!=std::to_string(size) || headers.size()-body>size)return Result::Http;
        size_t used=headers.size()-body;
        std::memcpy(out,headers.data()+body,used);
        while(used<size){
            int n=session.read(out+used,std::min<size_t>(16384,size-used));
            if(n<=0)return Result::Failed;
            used+=n;
            percent=int(100*used/size);
        }
        return Result::Ok;
    }
    return Result::Failed;
}
}
Result get(const std::string &url,uint8_t *out,size_t size,const std::atomic<bool> &cancel,std::atomic<int> &percent){
    percent=0;
    auto result=fetch(url,out,size,cancel,percent);
    return cancel?Result::Cancelled:result;
}
}
