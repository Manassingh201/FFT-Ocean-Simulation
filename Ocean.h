#ifndef OCEAN_H
#define OCEAN_H

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <vector>
#include <complex>
#include <random>
#include <string>
#include "Vector.h"
#include "fft.h"

// Complex number type
typedef std::complex<float> Complex;

// Vertex structure for ocean surface
struct VertexOcean {
    float x, y, z;          // current position
    float nx, ny, nz;       // normal
    float a, b;             // htilde0 real and imaginary parts
    float _a, _b;           // htilde0 conjugate real and imaginary parts
    float ox, oy, oz;       // original position
};

// Structure for wave evaluation results
struct WaveData {
    Complex h;              // wave height
    Vector2 D;              // displacement
    Vector3 n;              // normal
};

// Ocean simulation class
class Ocean {
private:
    static const float g;   // gravity constant
    int N;                  // grid dimension (power of 2)
    int Nplus1;            // N + 1 for tiling
    int log_2_N;           // log2(N) for FFT
    float A;               // Phillips spectrum parameter
    Vector2 w;             // wind direction and speed
    float length;          // patch length
    bool useFFT;           // Flag to enable/disable FFT
    
    std::vector<VertexOcean> vertices;
    std::vector<unsigned int> indices;
    
    // FFT arrays
    std::vector<Complex> h_tilde;       // height field
    std::vector<Complex> h_tilde_slopex; // x-slope field
    std::vector<Complex> h_tilde_slopez; // z-slope field
    std::vector<Complex> h_tilde_dx;     // x-displacement field
    std::vector<Complex> h_tilde_dz;     // z-displacement field
    
    // FFT object
    cFFT* fft;
    
    GLuint VBO, EBO, VAO;
    GLuint shaderProgram;
    
    // Shader uniform locations
    GLint projectionLoc, viewLoc, modelLoc;
    GLint lightPosLoc;
    
    // Random number generator
    std::random_device rd;
    std::mt19937 gen;
    std::normal_distribution<float> dis;

public:
    Ocean(int N, float A, Vector2 wind, float length, bool useFFT = true);
    ~Ocean();
    
    void initializeData();  // Initialize data structures (no OpenGL)
    void initializeGL();    // Initialize OpenGL objects (must be called after GLAD is initialized)
    void evaluateWaves(float t);
    void render(const glm::mat4& projection, const glm::mat4& view, 
                const glm::mat4& model, const glm::vec3& lightPos);
    
    // Toggle FFT on/off
    void setUseFFT(bool flag) { useFFT = flag; }
    bool isUsingFFT() const { return useFFT; }
    
private:
    float dispersion(int n_prime, int m_prime);
    float phillips(int n_prime, int m_prime);
    Complex hTilde_0(int n_prime, int m_prime);
    Complex hTilde(float t, int n_prime, int m_prime);
    WaveData evaluateWaveAt(Vector2 x, float t);
    
    // FFT specific functions
    void initializeFFT();
    void evaluateWavesFFT(float t);
    void evaluateWavesDirect(float t);
    void calculateFFTArrays(float t);
    int getIndex(int i, int j) const { return i * N + j; }
    
    GLuint compileShader(const std::string& source, GLenum type);
    GLuint createShaderProgram();
    
    Complex gaussianRandom();
    
    // Helper function to check if N is power of 2
    bool isPowerOf2(int n);
    int log2(int n);
};

#endif // OCEAN_H

