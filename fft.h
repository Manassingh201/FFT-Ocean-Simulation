#ifndef FFT_H
#define FFT_H

#include <complex>
#include <cmath>

typedef std::complex<float> Complex;

class cFFT {
private:
    unsigned int N;
    unsigned int log_2_N;
    unsigned int* reversed;
    Complex** W;
    Complex* c[2];
    int which;
    float pi2;

public:
    cFFT(unsigned int N);
    ~cFFT();
    
    void fft(Complex* input, Complex* output, int stride = 1, int offset = 0);
    
private:
    unsigned int reverse(unsigned int i);
    Complex w(unsigned int x, unsigned int N);
};

#endif // FFT_H
