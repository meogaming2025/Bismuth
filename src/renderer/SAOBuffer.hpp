#pragma once

#include "Buffer.hpp"
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>

template <typename T>
struct RefLikePtr {
    T* ptr = nullptr;

    operator T() const {
        return *ptr;
    }

    T& operator=(const T& value) {
        *ptr = value;
        return *ptr;
    }
};

#define __SAO_VARS_AS_TEMPLATE_ARGS(B, Binding, Type, Name) , Type
#define __SAO_VARS_AS_ENTRY_MEMBERS(B, Binding, Type, Name) RefLikePtr<Type> Name;
#define __SAO_VARS_AS_ARRAY_ENTRY(B, Binding, Type, Name) Binding,
#define __SAO_VARS_AS_NAME_ENTRY(B, Binding, Type, Name) #Name,
#define __SAO_VARS_COUNT(B, Binding, Type, Name) + 1

#define SAO_BUFFER(Vars_, Name_) \
    struct Name_ { \
        constexpr static const char* __name = #Name_; \
        constexpr static unsigned int __bindingIds[] = { Vars_(, __SAO_VARS_AS_ARRAY_ENTRY) }; \
        constexpr static const char* __varNames[] = { Vars_(, __SAO_VARS_AS_NAME_ENTRY) }; \
        using Buffer = SAOBuffer<Name_ Vars_(, __SAO_VARS_AS_TEMPLATE_ARGS)>; \
        union { \
            unsigned char* __variables[0 Vars_(, __SAO_VARS_COUNT)]; \
            struct { \
                Vars_(, __SAO_VARS_AS_ENTRY_MEMBERS) \
            }; \
        }; \
    };

template <typename Entry_, typename... Vars_>
class SAOBuffer;

#define TOTAL_SPRITE_COUNT 0

#include "../../resources/shaders/headers/shared.h"

/*
    Allows organizing struct-of-arrays GPU buffers cleanly.
*/
template <typename Entry_, typename... Vars_>
class SAOBuffer {
public:
    SAOBuffer() = default;

    Entry_ at(std::size_t index) {
        assert(mappedBuffer[0] != nullptr);
        Entry_ entry;
        fillEntryRecursive<Vars_...>(entry, 0, index);
        return entry;
    }

    Entry_ operator[](std::size_t index) {
        return at(index);
    }

    void bind() const {
        bindBuffersRecursive<Vars_...>(0);
    }

    void flushAll() const {
        for (std::size_t i = 0; i < sizeof...(Vars_); i++) {
            if (buffers[i]) {
                buffers[i]->flush(0, static_cast<GLsizeiptr>(buffers[i]->getSize()));
            }
        }
    }

    void flushAllAndUnmap() {
        flushAll();
        for (std::size_t i = 0; i < sizeof...(Vars_); i++) {
            if (buffers[i]) {
                buffers[i]->unmap();
            }
            mappedBuffer[i] = nullptr;
        }
    }

    static std::unique_ptr<SAOBuffer<Entry_, Vars_...>> create(
        std::size_t entryCount,
        GLenum usage,
        bool shouldMap = true
    ) {
        auto ret = std::make_unique<SAOBuffer<Entry_, Vars_...>>();
        if (ret->init(entryCount, usage, shouldMap)) {
            return ret;
        }
        return nullptr;
    }

    inline std::size_t getByteSize() const {
        std::size_t total = 0;
        for (std::size_t i = 0; i < sizeof...(Vars_); i++) {
            if (buffers[i]) {
                total += buffers[i]->getSize();
            }
        }
        return total;
    }

private:
    template <typename Var_, typename... OtherVars_>
    bool createBuffersRecursive(std::size_t index, bool shouldMap) {
        std::size_t byteSize = sizeof(Var_) * entryCount;
        std::string bufName = std::string(Entry_::__name) + "_" + Entry_::__varNames[index];
        buffers[index] = std::make_unique<Buffer>(bufName, byteSize, GL_SHADER_STORAGE_BUFFER, usage);
        if (!buffers[index]) {
            return false;
        }

        if (shouldMap && byteSize > 0) {
            mappedBuffer[index] = static_cast<unsigned char*>(buffers[index]->mapReadWrite());
        } else {
            mappedBuffer[index] = nullptr;
        }

        if constexpr (sizeof...(OtherVars_) > 0) {
            return createBuffersRecursive<OtherVars_...>(index + 1, shouldMap);
        }
        return true;
    }

    bool init(std::size_t count, GLenum bufUsage, bool shouldMap) {
        this->entryCount = count;
        this->usage = bufUsage;
        return createBuffersRecursive<Vars_...>(0, shouldMap);
    }

    template <typename Var_, typename... OtherVars_>
    void fillEntryRecursive(Entry_& entry, std::size_t varIndex, std::size_t dataIndex) {
        entry.__variables[varIndex] = mappedBuffer[varIndex] + sizeof(Var_) * dataIndex;

        if constexpr (sizeof...(OtherVars_) > 0) {
            fillEntryRecursive<OtherVars_...>(entry, varIndex + 1, dataIndex);
        }
    }

    template <typename Var_, typename... OtherVars_>
    void bindBuffersRecursive(std::size_t varIndex) const {
        if (buffers[varIndex]) {
            buffers[varIndex]->bindAsStorageBuffer(Entry_::__bindingIds[varIndex]);
        }

        if constexpr (sizeof...(OtherVars_) > 0) {
            bindBuffersRecursive<OtherVars_...>(varIndex + 1);
        }
    }

private:
    GLenum usage = GL_DYNAMIC_COPY;
    std::unique_ptr<Buffer> buffers[sizeof...(Vars_)] = { nullptr };
    unsigned char* mappedBuffer[sizeof...(Vars_)] = { nullptr };
    std::size_t entryCount = 0;
};
