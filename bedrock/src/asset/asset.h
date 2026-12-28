#pragma once
#include "uuid.h"
#include "bedrock/core.h"
#include <string>
#include <string_view>


namespace brk {

    using AssetHandle = UUid;
    const AssetHandle NullAsset = UUidNull; 


    enum class AssetType: int {
        None = 0,
        Shader,
        Texture,
    };

    inline const char* AssetTypeToString(AssetType type) {
        switch (type) {
            case AssetType::Shader: return "Shader";
            case AssetType::Texture: return "Texture";
            case AssetType::None: return "None";
        }
        return "None";
    }

    inline bool AssetTypeFromString(const std::string& str, AssetType& out) {
        if (str == "None") { out = AssetType::None; return true; }
        if (str == "Shader") { out = AssetType::Shader; return true; }
        if (str == "Texture") { out = AssetType::Texture; return true; }
        return false;
    }

    inline bool AssetPathEndsWith(const std::string& path, std::string_view suffix) {
        return path.size() >= suffix.size() &&
               std::string_view(path).substr(path.size() - suffix.size()) == suffix;
    }

    inline AssetType GetAssetTypeFromPath(const std::string& filepath) {
        if (AssetPathEndsWith(filepath, ".glsl") ||
            AssetPathEndsWith(filepath, ".vert") ||
            AssetPathEndsWith(filepath, ".frag") ||
            AssetPathEndsWith(filepath, ".shader")) {
            return AssetType::Shader;
        }
        if (AssetPathEndsWith(filepath, ".png") || AssetPathEndsWith(filepath, ".jpg")) {
            return AssetType::Texture;
        }
        return AssetType::None;
    }


    class Asset {
    public:
    virtual ~Asset() = default;
    virtual const AssetType GetType() const = 0;
    };

    class AssetImporter {
    public:
        virtual Ref<Asset> Import(const std::string& path) = 0;
        virtual ~AssetImporter() = default;
    };

    static AssetImporter* GetAssetImporter(AssetType type); 

    class AssetMeta {
    public:
        virtual ~AssetMeta() = default;
        AssetMeta(const UUid& id, uint64_t version, AssetType type, const std::string& path)
            : m_assetId(id), m_version(version), m_type(type), m_path(path) {}
        const UUid& GetUuid() const { return m_assetId; }
        uint64_t GetVersion() const { return m_version; }
        AssetType GetType() const { return m_type; }
        const std::string& GetPath() const { return m_path; }

        bool operator==(const AssetMeta& other) const {
            return m_assetId == other.m_assetId && m_version == other.m_version &&
                   m_type == other.m_type && m_path == other.m_path;
        }

    protected:
        AssetHandle m_assetId;
        uint64_t m_version = 0;
        AssetType m_type = AssetType::None;
        std::string m_path;
    };

    static AssetMeta NullMeta{UUidNull, 0, AssetType::None, ""};
}

