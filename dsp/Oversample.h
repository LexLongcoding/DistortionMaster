#pragma once
#include <cmath>
#include <cstdint>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#if defined(__SSE2__) || defined(_M_X64)
 #include <immintrin.h>
 struct NoDenormals { unsigned o; NoDenormals():o(_mm_getcsr()){ _mm_setcsr(o|0x8040); } ~NoDenormals(){ _mm_setcsr(o); } };
#elif defined(__aarch64__)
 struct NoDenormals { uint64_t o; NoDenormals(){ asm volatile("mrs %0, fpcr":"=r"(o)); asm volatile("msr fpcr, %0"::"r"(o|(1ull<<24))); } ~NoDenormals(){ asm volatile("msr fpcr, %0"::"r"(o)); } };
#else
 struct NoDenormals {};
#endif

// Polyphase allpass half-band (elliptic): steep, and effectively zero latency for live playing.
template<int NC> struct HalfBand {
    double c[NC], x1[NC]={}, y1[NC]={};
    explicit HalfBand(double tr) {
        double k=std::tan((1-tr*2)*M_PI/4); k*=k;
        const double kk=std::pow(1-k*k,.25), e=.5*(1-kk)/(1+kk), e4=e*e*e*e, q=e*(1+e4*(2+e4*(15+150*e4)));
        const int ord=NC*2+1;
        for(int i=0;i<NC;i++){ const int ci=i+1; double n=0,d=0,t; int j=1,m=0;
            do{ t=std::pow(q,m*(m+1))*std::sin((m*2+1)*ci*M_PI/ord)*j; n+=t; j=-j; m++; }while(std::fabs(t)>1e-100);
            j=-1; m=1; do{ t=std::pow(q,m*m)*std::cos(m*2*ci*M_PI/ord)*j; d+=t; j=-j; m++; }while(std::fabs(t)>1e-100);
            const double w=n*std::pow(q,.25)/(d+.5), w2=w*w, x=std::sqrt((1-w2*k)*(1-w2/k))/(1+w2); c[i]=(1-x)/(1+x); }
    }
    inline double path(int s,double x){ for(int i=s;i<NC;i+=2){ const double y=c[i]*(x-y1[i])+x1[i]; x1[i]=x; y1[i]=y; x=y; } return x; }
    inline void up(double in,double&a,double&b){ a=path(0,in); b=path(1,in); }
    inline double down(double a,double b){ return .5*(path(0,b)+path(1,a)); }
};

