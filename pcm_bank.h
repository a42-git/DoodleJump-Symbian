#ifndef PCM_BANK_H
#define PCM_BANK_H
#include <QFile>
#include <QByteArray>
#include <QString>
// File format: 8-byte magic, 20 little-endian byte lengths, then PCM in ID order.
inline bool readPcmBank(const QString &path, QByteArray *out) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) return false;
    const QByteArray header=file.read(88);
    if(header.size()!=88 || header.left(8)!="DJPCM001") return false;
    unsigned sizes[20]; qint64 total=88;
    for(int i=0;i<20;++i){
        const unsigned char *p=reinterpret_cast<const unsigned char*>(header.constData()+8+4*i);
        sizes[i]=unsigned(p[0])|(unsigned(p[1])<<8)|(unsigned(p[2])<<16)|(unsigned(p[3])<<24);
        if(!sizes[i] || (sizes[i]&1) || sizes[i]>16u*1024u*1024u) return false;
        total+=sizes[i];
    }
    if(total>88+16*1024*1024 || file.size()!=total) return false;
    QByteArray staged[31]; int n=0;
    for(int id=4;id<=24;++id){if(id==18)continue;
        const int size=int(sizes[n++]); staged[id]=file.read(size);
        if(staged[id].size()!=size)return false;
    }
    for(int id=4;id<=24;++id)if(id!=18)out[id]=staged[id];
    return true;
}
#endif
