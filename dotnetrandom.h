#ifndef DOTNETRANDOM_H
#define DOTNETRANDOM_H
#include <stdint.h>
// Legacy .NET Framework Random.Next(): subtractive generator, 56-entry table.
struct DotNetRandom {
    int32_t table[56]; int i,j;
    void seed(uint32_t bits) {
        const int32_t M=2147483647;
        int64_t signedSeed=bits<=2147483647u?int64_t(bits):int64_t(bits)-4294967296LL;
        int32_t magnitude=signedSeed==-2147483648LL?M:int32_t(signedSeed<0?-signedSeed:signedSeed);
        // Emulate the unchecked signed 32-bit operations of the original.
        int32_t mj=161803398-magnitude, mk=1;
        table[0]=0;table[55]=mj;
        for(int n=1;n<55;++n){int ii=(21*n)%55;table[ii]=mk;mk=sub(mj,mk);if(mk<0)mk+=M;mj=table[ii];}
        for(int k=1;k<5;++k)for(int n=1;n<56;++n){table[n]=sub(table[n],table[1+(n+30)%55]);if(table[n]<0)table[n]+=M;}
        i=0;j=21;
    }
    static int32_t sub(int32_t a,int32_t b){uint32_t v=uint32_t(a)-uint32_t(b);return v<=2147483647u?int32_t(v):int32_t(int64_t(v)-4294967296LL);}
    uint32_t next(){const int32_t M=2147483647;if(++i>=56)i=1;if(++j>=56)j=1;int32_t v=sub(table[i],table[j]);if(v==M)--v;if(v<0)v+=M;table[i]=v;return uint32_t(v);}
};
#endif
