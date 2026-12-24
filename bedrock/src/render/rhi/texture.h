#pragma once
#include<string>
#include "bedrock/core.h"


namespace brk {

    class Texture2D {
    public:
    Texture2D(const std::string& filepath): m_filepath(filepath) {
    }
    explicit Texture2D(const unsigned char *data, int width, int height, int channels)
        :m_width(width), m_height(height), m_channels(channels) {}
    virtual ~Texture2D() {}
    virtual void Bind(int slot) = 0;
    virtual void Unbind() = 0;
    virtual unsigned int GetRenderId() const = 0;
    virtual void Resize(int width, int height) = 0;

    static Ref<Texture2D> Create(const unsigned char *data, int width, int height, int channels);
    static Texture2D* Create(const std::string& filepath);
    protected:
        std::string m_filepath;
        int m_width = 0, m_height = 0, m_channels = 0;
    };
}
