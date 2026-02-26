#pragma once
#include <string>
#include <fstream>
#include <sstream>
#include <iostream>

#include <glad/gl.h>

// =============================================================================
// OpenGL Shader Loader & Manager
// =============================================================================

namespace rendering {

class Shader {
public:
    unsigned int ID = 0;

    Shader() = default;

    // Load from file paths
    bool loadFromFiles(const std::string& vertexPath, const std::string& fragmentPath) {
        std::string vertCode = readFile(vertexPath);
        std::string fragCode = readFile(fragmentPath);
        if (vertCode.empty() || fragCode.empty()) return false;
        return compile(vertCode.c_str(), fragCode.c_str());
    }

    // Load from source strings
    bool loadFromSource(const char* vertexSource, const char* fragmentSource) {
        return compile(vertexSource, fragmentSource);
    }

    void use() const {
        glUseProgram(ID);
    }

    // Uniform setters
    void setBool(const std::string& name, bool value) const {
        glUniform1i(glGetUniformLocation(ID, name.c_str()), (int)value);
    }
    void setInt(const std::string& name, int value) const {
        glUniform1i(glGetUniformLocation(ID, name.c_str()), value);
    }
    void setFloat(const std::string& name, float value) const {
        glUniform1f(glGetUniformLocation(ID, name.c_str()), value);
    }
    void setVec3(const std::string& name, float x, float y, float z) const {
        glUniform3f(glGetUniformLocation(ID, name.c_str()), x, y, z);
    }
    void setVec4(const std::string& name, float x, float y, float z, float w) const {
        glUniform4f(glGetUniformLocation(ID, name.c_str()), x, y, z, w);
    }
    void setMat4(const std::string& name, const float* value) const {
        glUniformMatrix4fv(glGetUniformLocation(ID, name.c_str()), 1, GL_FALSE, value);
    }

    ~Shader() {
        if (ID) glDeleteProgram(ID);
    }

    // Move semantics
    Shader(Shader&& other) noexcept : ID(other.ID) { other.ID = 0; }
    Shader& operator=(Shader&& other) noexcept {
        if (this != &other) {
            if (ID) glDeleteProgram(ID);
            ID = other.ID;
            other.ID = 0;
        }
        return *this;
    }
    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;

private:
    std::string readFile(const std::string& path) {
        std::ifstream file(path);
        if (!file.is_open()) {
            std::cerr << "[Shader] Failed to open: " << path << std::endl;
            return "";
        }
        std::stringstream ss;
        ss << file.rdbuf();
        return ss.str();
    }

    bool compile(const char* vertexSource, const char* fragmentSource) {
        unsigned int vertex, fragment;
        int success;
        char infoLog[512];

        // Vertex shader
        vertex = glCreateShader(GL_VERTEX_SHADER);
        glShaderSource(vertex, 1, &vertexSource, NULL);
        glCompileShader(vertex);
        glGetShaderiv(vertex, GL_COMPILE_STATUS, &success);
        if (!success) {
            glGetShaderInfoLog(vertex, 512, NULL, infoLog);
            std::cerr << "[Shader] Vertex compilation failed:\n" << infoLog << std::endl;
            glDeleteShader(vertex);
            return false;
        }

        // Fragment shader
        fragment = glCreateShader(GL_FRAGMENT_SHADER);
        glShaderSource(fragment, 1, &fragmentSource, NULL);
        glCompileShader(fragment);
        glGetShaderiv(fragment, GL_COMPILE_STATUS, &success);
        if (!success) {
            glGetShaderInfoLog(fragment, 512, NULL, infoLog);
            std::cerr << "[Shader] Fragment compilation failed:\n" << infoLog << std::endl;
            glDeleteShader(vertex);
            glDeleteShader(fragment);
            return false;
        }

        // Link
        ID = glCreateProgram();
        glAttachShader(ID, vertex);
        glAttachShader(ID, fragment);
        glLinkProgram(ID);
        glGetProgramiv(ID, GL_LINK_STATUS, &success);
        if (!success) {
            glGetProgramInfoLog(ID, 512, NULL, infoLog);
            std::cerr << "[Shader] Linking failed:\n" << infoLog << std::endl;
            glDeleteShader(vertex);
            glDeleteShader(fragment);
            glDeleteProgram(ID);
            ID = 0;
            return false;
        }

        glDeleteShader(vertex);
        glDeleteShader(fragment);
        return true;
    }
};

} // namespace rendering
