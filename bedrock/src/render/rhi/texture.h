#pragma once
#include<string>


namespace brk {

    class Texture2D {
    public:
    Texture2D(const std::string& filepath): m_filepath(filepath) {
    }
    virtual ~Texture2D() {}
    virtual void Bind(int slot) = 0;
    virtual void Unbind() = 0;

    static Texture2D* Create(const std::string& filepath);
    protected:
        const std::string& m_filepath;
    };
}
