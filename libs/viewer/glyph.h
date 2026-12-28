#pragma once
#include <QQuickPaintedItem>
#include <QQmlEngine>
#include <QFile>
#include <QPainter>
#include <QSvgRenderer>

class Glyph : public QQuickPaintedItem {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QString name MEMBER name NOTIFY glyphChanged FINAL)
    Q_PROPERTY(QColor ink MEMBER ink NOTIFY glyphChanged FINAL)
public:
    explicit Glyph(QQuickItem *parent=nullptr):QQuickPaintedItem(parent){
        setImplicitSize(20,20);
        setAntialiasing(true);
        connect(this,&Glyph::glyphChanged,this,[this]{
            source.clear();
            if(!name.isEmpty()&&!name.contains('/')&&!name.contains('\\')){
                QFile f(":/qt/qml/Dualink/Viewer/lucide/"+name+".svg");
                if(f.open(QFile::ReadOnly))source=f.readAll().replace("currentColor",ink.name().toLatin1());
            }
            update();
        });
    }
    void paint(QPainter *p) override {
        if(source.isEmpty())return;
        QSvgRenderer svg(source);
        p->setRenderHint(QPainter::Antialiasing);
        p->setOpacity(ink.alphaF());
        auto r=boundingRect();
        const auto edge=qMin(r.width(),r.height());
        svg.render(p,QRectF((r.width()-edge)/2,(r.height()-edge)/2,edge,edge));
    }
signals:
    void glyphChanged();
private:
    QString name;
    QColor ink{Qt::black};
    QByteArray source;
};
