#include "Ocean.h"
#include <iostream>
#include <cmath>
#include <cstdlib>
#include <string>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

const float Ocean::g = 9.81f;

float uniformRandomVariable() {
    return (float)rand() / RAND_MAX;
}

Ocean::Ocean(int N, float A, Vector2 wind, float length, bool useFFT) 
    : N(N), Nplus1(N + 1), A(A), w(wind), length(length), useFFT(useFFT),
      fft(nullptr), gen(rd()), dis(0.0f, 1.0f) {
    
    // Validate that N is a power of 2 if using FFT
    if (useFFT && !isPowerOf2(N)) {
        std::cerr << "Warning: N must be a power of 2 for FFT. Disabling FFT." << std::endl;
        this->useFFT = false;
    }
    
    if (useFFT) {
        log_2_N = log2(N);
        initializeFFT();
    }
    
    initializeData();  // Only initialize data, not OpenGL
}

Ocean::~Ocean() {
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteBuffers(1, &EBO);
    glDeleteProgram(shaderProgram);
    
    if (fft) {
        delete fft;
    }
}

bool Ocean::isPowerOf2(int n) {
    return n > 0 && (n & (n - 1)) == 0;
}

int Ocean::log2(int n) {
    int result = 0;
    while (n > 1) {
        n >>= 1;
        result++;
    }
    return result;
}

void Ocean::initializeFFT() {
    int size = N * N;
    h_tilde.resize(size);
    h_tilde_slopex.resize(size);
    h_tilde_slopez.resize(size);
    h_tilde_dx.resize(size);
    h_tilde_dz.resize(size);
    
    // Create FFT object
    fft = new cFFT(N);
}

Complex Ocean::gaussianRandom() {
    float x1, x2, w;
    do {
        x1 = 2.f * uniformRandomVariable() - 1.f;
        x2 = 2.f * uniformRandomVariable() - 1.f;
        w = x1 * x1 + x2 * x2;
    } while (w >= 1.f);
    w = sqrt((-2.f * log(w)) / w);
    return Complex(x1 * w, x2 * w);
}

float Ocean::dispersion(int n_prime, int m_prime) {
    float w_0 = 2.0f * M_PI / 200.0f;
    float kx = M_PI * (2 * n_prime - N) / length;
    float kz = M_PI * (2 * m_prime - N) / length;
    return floor(sqrt(g * sqrt(kx * kx + kz * kz)) / w_0) * w_0;
}

float Ocean::phillips(int n_prime, int m_prime) {
    Vector2 k(M_PI * (2 * n_prime - N) / length,
              M_PI * (2 * m_prime - N) / length);
    
    float k_length = k.length();
    if (k_length < 0.000001f) return 0.0f;
    
    float k_length2 = k_length * k_length;
    float k_length4 = k_length2 * k_length2;
    
    Vector2 k_unit = k.normalize();
    Vector2 w_unit = w.normalize();
    float k_dot_w = k_unit.dot(w_unit);
    float k_dot_w2 = k_dot_w * k_dot_w;
    
    float w_length = w.length();
    float L = w_length * w_length / g;
    float L2 = L * L;
    
    // Small wave suppression
    float damping = 0.001f;
    float l2 = L2 * damping * damping;
    
    return A * exp(-1.0f / (k_length2 * L2)) / k_length4 * k_dot_w2 * exp(-k_length2 * l2);
}

Complex Ocean::hTilde_0(int n_prime, int m_prime) {
    Complex r = gaussianRandom();
    return r * sqrt(phillips(n_prime, m_prime) / 2.0f);
}

Complex Ocean::hTilde(float t, int n_prime, int m_prime) {
    int index = m_prime * Nplus1 + n_prime;
    
    Complex htilde0(vertices[index].a, vertices[index].b);
    Complex htilde0_conj(vertices[index]._a, vertices[index]._b);
    
    float omega_t = dispersion(n_prime, m_prime) * t;
    
    Complex c0(cos(omega_t), sin(omega_t));
    Complex c1(cos(omega_t), -sin(omega_t));
    
    return htilde0 * c0 + htilde0_conj * c1;
}

void Ocean::calculateFFTArrays(float t) {
    int index;
    
    for (int m_prime = 0; m_prime < N; m_prime++) {
        for (int n_prime = 0; n_prime < N; n_prime++) {
            index = getIndex(m_prime, n_prime);
            
            Vector2 k(2.0f * M_PI * (n_prime - N / 2.0f) / length,
                      2.0f * M_PI * (m_prime - N / 2.0f) / length);
            float k_length = k.length();
            
            Complex htilde_c = hTilde(t, n_prime, m_prime);
            
            h_tilde[index] = htilde_c;
            
            h_tilde_slopex[index] = Complex(0.0f, k.x) * htilde_c;
            h_tilde_slopez[index] = Complex(0.0f, k.y) * htilde_c;
            
            if (k_length > 0.000001f) {
                h_tilde_dx[index] = Complex(0.0f, -k.x / k_length) * htilde_c;
                h_tilde_dz[index] = Complex(0.0f, -k.y / k_length) * htilde_c;
            } else {
                h_tilde_dx[index] = Complex(0.0f, 0.0f);
                h_tilde_dz[index] = Complex(0.0f, 0.0f);
            }
        }
    }
    
    // Perform FFT on all arrays using the new cFFT class
    for (int m_prime = 0; m_prime < N; m_prime++) {
        // FFT on rows for h_tilde
        fft->fft(&h_tilde[getIndex(m_prime, 0)], &h_tilde[getIndex(m_prime, 0)], 1, 0);
        
        // FFT on rows for slope x
        fft->fft(&h_tilde_slopex[getIndex(m_prime, 0)], &h_tilde_slopex[getIndex(m_prime, 0)], 1, 0);
        
        // FFT on rows for slope z
        fft->fft(&h_tilde_slopez[getIndex(m_prime, 0)], &h_tilde_slopez[getIndex(m_prime, 0)], 1, 0);
        
        // FFT on rows for displacement x
        fft->fft(&h_tilde_dx[getIndex(m_prime, 0)], &h_tilde_dx[getIndex(m_prime, 0)], 1, 0);
        
        // FFT on rows for displacement z
        fft->fft(&h_tilde_dz[getIndex(m_prime, 0)], &h_tilde_dz[getIndex(m_prime, 0)], 1, 0);
    }
    
    // FFT on columns
    for (int n_prime = 0; n_prime < N; n_prime++) {
        // FFT on columns for h_tilde
        fft->fft(&h_tilde[getIndex(0, n_prime)], &h_tilde[getIndex(0, n_prime)], N, 0);
        
        // FFT on columns for slope x
        fft->fft(&h_tilde_slopex[getIndex(0, n_prime)], &h_tilde_slopex[getIndex(0, n_prime)], N, 0);
        
        // FFT on columns for slope z
        fft->fft(&h_tilde_slopez[getIndex(0, n_prime)], &h_tilde_slopez[getIndex(0, n_prime)], N, 0);
        
        // FFT on columns for displacement x
        fft->fft(&h_tilde_dx[getIndex(0, n_prime)], &h_tilde_dx[getIndex(0, n_prime)], N, 0);
        
        // FFT on columns for displacement z
        fft->fft(&h_tilde_dz[getIndex(0, n_prime)], &h_tilde_dz[getIndex(0, n_prime)], N, 0);
    }
}

void Ocean::evaluateWavesFFT(float t) {
    float lambda = -1.0f; // Choppiness factor
    calculateFFTArrays(t);
    
    int sign;
    float signs[] = { 1.0f, -1.0f };
    
    for (int m_prime = 0; m_prime < N; m_prime++) {
        for (int n_prime = 0; n_prime < N; n_prime++) {
            int index = m_prime * Nplus1 + n_prime;    // for vertices
            int fft_index = getIndex(m_prime, n_prime); // for FFT arrays
            
            sign = signs[(n_prime + m_prime) & 1];
            
            vertices[index].y = h_tilde[fft_index].real() * sign;
            
            vertices[index].x = vertices[index].ox + lambda * h_tilde_dx[fft_index].real() * sign;
            vertices[index].z = vertices[index].oz + lambda * h_tilde_dz[fft_index].real() * sign;
            
            Vector3 normal(-h_tilde_slopex[fft_index].real() * sign, 
                          1.0f, 
                          -h_tilde_slopez[fft_index].real() * sign);
            normal = normal.normalize();
            
            vertices[index].nx = normal.x;
            vertices[index].ny = normal.y;
            vertices[index].nz = normal.z;
            
            // Handle tiling - copy edge vertices to opposite edges for seamless wrapping
            
            // Copy left edge to right edge (n_prime = 0 -> n_prime = N)
            if (n_prime == 0) {
                int tileIndex = m_prime * Nplus1 + N;
                vertices[tileIndex].y = h_tilde[fft_index].real() * sign;
                vertices[tileIndex].x = vertices[tileIndex].ox + lambda * h_tilde_dx[fft_index].real() * sign;
                vertices[tileIndex].z = vertices[tileIndex].oz + lambda * h_tilde_dz[fft_index].real() * sign;
                vertices[tileIndex].nx = normal.x;
                vertices[tileIndex].ny = normal.y;
                vertices[tileIndex].nz = normal.z;
            }
            
            // Copy bottom edge to top edge (m_prime = 0 -> m_prime = N)
            if (m_prime == 0) {
                int tileIndex = N * Nplus1 + n_prime;
                vertices[tileIndex].y = h_tilde[fft_index].real() * sign;
                vertices[tileIndex].x = vertices[tileIndex].ox + lambda * h_tilde_dx[fft_index].real() * sign;
                vertices[tileIndex].z = vertices[tileIndex].oz + lambda * h_tilde_dz[fft_index].real() * sign;
                vertices[tileIndex].nx = normal.x;
                vertices[tileIndex].ny = normal.y;
                vertices[tileIndex].nz = normal.z;
            }
            
            // Copy corner (bottom-left to top-right)
            if (n_prime == 0 && m_prime == 0) {
                int cornerIndex = N * Nplus1 + N;
                vertices[cornerIndex].y = h_tilde[fft_index].real() * sign;
                vertices[cornerIndex].x = vertices[cornerIndex].ox + lambda * h_tilde_dx[fft_index].real() * sign;
                vertices[cornerIndex].z = vertices[cornerIndex].oz + lambda * h_tilde_dz[fft_index].real() * sign;
                vertices[cornerIndex].nx = normal.x;
                vertices[cornerIndex].ny = normal.y;
                vertices[cornerIndex].nz = normal.z;
            }
        }
    }
}

WaveData Ocean::evaluateWaveAt(Vector2 x, float t) {
    WaveData result;
    result.h = Complex(0.0f, 0.0f);
    result.D = Vector2(0.0f, 0.0f);
    result.n = Vector3(0.0f, 0.0f, 0.0f);
    
    for (int m_prime = 0; m_prime < N; m_prime++) {
        float kz = 2.0f * M_PI * (m_prime - N / 2.0f) / length;
        for (int n_prime = 0; n_prime < N; n_prime++) {
            float kx = 2.0f * M_PI * (n_prime - N / 2.0f) / length;
            Vector2 k(kx, kz);
            
            float k_length = k.length();
            float k_dot_x = k.dot(x);
            
            Complex c(cos(k_dot_x), sin(k_dot_x));
            Complex htilde_c = hTilde(t, n_prime, m_prime) * c;
            
            result.h = result.h + htilde_c;
            result.n = result.n + Vector3(-kx * htilde_c.imag(), 0.0f, -kz * htilde_c.imag());
            
            if (k_length > 0.000001f) {
                result.D = result.D + Vector2(kx / k_length * htilde_c.imag(), 
                                            kz / k_length * htilde_c.imag());
            }
        }
    }
    
    result.n = (Vector3(0.0f, 1.0f, 0.0f) - result.n).normalize();
    return result;
}

void Ocean::evaluateWavesDirect(float t) {
    float lambda = -1.0f; // Choppiness factor
    
    for (int m_prime = 0; m_prime < N; m_prime++) {
        for (int n_prime = 0; n_prime < N; n_prime++) {
            int index = m_prime * Nplus1 + n_prime;
            
            Vector2 x(vertices[index].ox, vertices[index].oz);
            WaveData wave = evaluateWaveAt(x, t);
            
            vertices[index].y = wave.h.real();
            vertices[index].x = vertices[index].ox + lambda * wave.D.x;
            vertices[index].z = vertices[index].oz + lambda * wave.D.y;
            
            vertices[index].nx = wave.n.x;
            vertices[index].ny = wave.n.y;
            vertices[index].nz = wave.n.z;
        }
    }
}

void Ocean::evaluateWaves(float t) {
    if (useFFT) {
        evaluateWavesFFT(t);
    } else {
        evaluateWavesDirect(t);
    }
}

void Ocean::initializeData() {
    // Initialize vertices
    vertices.resize(Nplus1 * Nplus1);
    
    for (int m_prime = 0; m_prime < Nplus1; m_prime++) {
        for (int n_prime = 0; n_prime < Nplus1; n_prime++) {
            int index = m_prime * Nplus1 + n_prime;
            
            Complex htilde0 = hTilde_0(n_prime, m_prime);
            Complex htilde0_conj = std::conj(hTilde_0(-n_prime, -m_prime));
            
            vertices[index].a = htilde0.real();
            vertices[index].b = htilde0.imag();
            vertices[index]._a = htilde0_conj.real();
            vertices[index]._b = htilde0_conj.imag();
            
            vertices[index].ox = vertices[index].x = (n_prime - N / 2.0f) * length / N;
            vertices[index].oy = vertices[index].y = 0.0f;
            vertices[index].oz = vertices[index].z = (m_prime - N / 2.0f) * length / N;
            
            vertices[index].nx = 0.0f;
            vertices[index].ny = 1.0f;
            vertices[index].nz = 0.0f;
        }
    }
    
    // Initialize indices for triangles
    indices.clear();
    for (int m_prime = 0; m_prime < N; m_prime++) {
        for (int n_prime = 0; n_prime < N; n_prime++) {
            int index = m_prime * Nplus1 + n_prime;
            
            // Two triangles per quad
            indices.push_back(index);
            indices.push_back(index + Nplus1);
            indices.push_back(index + Nplus1 + 1);
            
            indices.push_back(index);
            indices.push_back(index + Nplus1 + 1);
            indices.push_back(index + 1);
        }
    }
}

void Ocean::initializeGL() {
    // Create OpenGL objects
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);
    
    glBindVertexArray(VAO);
    
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(VertexOcean), 
                 vertices.data(), GL_DYNAMIC_DRAW);
    
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), 
                 indices.data(), GL_STATIC_DRAW);
    
    // Position attribute
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(VertexOcean), (void*)0);
    glEnableVertexAttribArray(0);
    
    // Normal attribute
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(VertexOcean), 
                         (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    
    glBindVertexArray(0);
    
    // Create shader program
    shaderProgram = createShaderProgram();
    
    // Get uniform locations
    projectionLoc = glGetUniformLocation(shaderProgram, "projection");
    viewLoc = glGetUniformLocation(shaderProgram, "view");
    modelLoc = glGetUniformLocation(shaderProgram, "model");
    lightPosLoc = glGetUniformLocation(shaderProgram, "lightPos");
}

GLuint Ocean::compileShader(const std::string& source, GLenum type) {
    GLuint shader = glCreateShader(type);
    const char* src = source.c_str();
    glShaderSource(shader, 1, &src, nullptr);
    glCompileShader(shader);
    
    // Check compilation status
    GLint success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        char infoLog[512];
        glGetShaderInfoLog(shader, 512, nullptr, infoLog);
        std::cerr << "Shader compilation failed: " << infoLog << std::endl;
    }
    
    return shader;
}

GLuint Ocean::createShaderProgram() {
    std::string vertexShaderSource = R"(
        #version 330 core
        layout (location = 0) in vec3 aPos;
        layout (location = 1) in vec3 aNormal;
        
        uniform mat4 model;
        uniform mat4 view;
        uniform mat4 projection;
        uniform vec3 lightPos;
        
        out vec3 FragPos;
        out vec3 Normal;
        out vec3 LightPos;
        out float FogFactor;
        
        void main() {
            vec4 viewPos = view * model * vec4(aPos, 1.0);
            FogFactor = min(-viewPos.z / 500.0, 1.0);
            
            gl_Position = projection * viewPos;
            FragPos = vec3(model * vec4(aPos, 1.0));
            Normal = mat3(transpose(inverse(model))) * aNormal;
            LightPos = lightPos;
        }
    )";
    
    std::string fragmentShaderSource = R"(
        #version 330 core
        in vec3 FragPos;
        in vec3 Normal;
        in vec3 LightPos;
        in float FogFactor;
        
        out vec4 FragColor;
        
        void main() {
            vec3 color = vec3(0.1, 0.4, 0.6);  // Darker ocean color
            vec3 ambient = 0.4 * color;
            
            vec3 norm = normalize(Normal);
            vec3 lightDir = normalize(LightPos - FragPos);
            float diff = max(dot(norm, lightDir), 0.0);
            vec3 diffuse = diff * color * 0.6;
            
            vec3 viewDir = normalize(-FragPos);
            vec3 halfwayDir = normalize(lightDir + viewDir);
            float spec = pow(max(dot(norm, halfwayDir), 0.0), 32.0);
            vec3 specular = spec * vec3(1.0, 1.0, 1.0) * 0.8;
            
            vec3 result = ambient + diffuse + specular;
            
            // Apply fog (reduced effect)
            vec3 fogColor = vec3(0.5, 0.7, 1.0);
            result = result * (1.0 - FogFactor * 0.5) + fogColor * (FogFactor * 0.3);
            
            FragColor = vec4(result, 1.0);
        }
    )";
    
    GLuint vertexShader = compileShader(vertexShaderSource, GL_VERTEX_SHADER);
    GLuint fragmentShader = compileShader(fragmentShaderSource, GL_FRAGMENT_SHADER);
    
    GLuint program = glCreateProgram();
    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);
    glLinkProgram(program);
    
    // Check linking status
    GLint success;
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success) {
        char infoLog[512];
        glGetProgramInfoLog(program, 512, nullptr, infoLog);
        std::cerr << "Shader program linking failed: " << infoLog << std::endl;
    }
    
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
    
    return program;
}

void Ocean::render(const glm::mat4& projection, const glm::mat4& view, 
                   const glm::mat4& model, const glm::vec3& lightPos) {
    // Update vertex buffer
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferSubData(GL_ARRAY_BUFFER, 0, vertices.size() * sizeof(VertexOcean), 
                    vertices.data());
    
    glUseProgram(shaderProgram);
    
    // Set uniforms
    glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));
    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));
    glUniform3fv(lightPosLoc, 1, glm::value_ptr(lightPos));
    
    glBindVertexArray(VAO);
    glDrawElements(GL_TRIANGLES, indices.size(), GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

