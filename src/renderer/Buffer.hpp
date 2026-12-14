#pragma once

#include "../platform_gl.hpp"
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <utility>

class Buffer {
public:
    GLuint id = 0;
    GLenum target = GL_SHADER_STORAGE_BUFFER;
    std::size_t size = 0;
    std::string name;

    Buffer() = default;

    Buffer(
        std::string bufferName,
        std::size_t byteSize,
        GLenum bufferTarget = GL_SHADER_STORAGE_BUFFER,
        GLenum usage = GL_DYNAMIC_COPY
    )
        : target(bufferTarget), size(byteSize), name(std::move(bufferName)) {
        glGenBuffers(1, &id);
        glBindBuffer(target, id);
        if (size > 0) {
            glBufferData(target, static_cast<GLsizeiptr>(size), nullptr, usage);
        }
        glBindBuffer(target, 0);
    }

    ~Buffer() {
        destroy();
    }

    Buffer(const Buffer&) = delete;
    Buffer& operator=(const Buffer&) = delete;

    Buffer(Buffer&& other) noexcept
        : id(other.id), target(other.target), size(other.size), name(std::move(other.name)) {
        other.id = 0;
        other.size = 0;
    }

    Buffer& operator=(Buffer&& other) noexcept {
        if (this != &other) {
            destroy();
            id = other.id;
            target = other.target;
            size = other.size;
            name = std::move(other.name);
            other.id = 0;
            other.size = 0;
        }
        return *this;
    }

    static Buffer create(
        const std::string& bufferName,
        std::size_t byteSize,
        GLenum usage = GL_DYNAMIC_COPY,
        GLenum bufferTarget = GL_SHADER_STORAGE_BUFFER
    ) {
        return Buffer(bufferName, byteSize, bufferTarget, usage);
    }

    static Buffer createDynamicDraw(
        const std::string& bufferName,
        std::size_t byteSize,
        GLenum bufferTarget = GL_SHADER_STORAGE_BUFFER
    ) {
        return Buffer(bufferName, byteSize, bufferTarget, GL_DYNAMIC_DRAW);
    }

    static Buffer createStaticDraw(
        const std::string& bufferName,
        std::size_t byteSize,
        GLenum bufferTarget = GL_SHADER_STORAGE_BUFFER
    ) {
        return Buffer(bufferName, byteSize, bufferTarget, GL_STATIC_DRAW);
    }

    static Buffer createGPUExclusive(
        const std::string& bufferName,
        std::size_t byteSize,
        GLenum bufferTarget = GL_SHADER_STORAGE_BUFFER,
        GLenum usage = GL_STATIC_DRAW
    ) {
        return Buffer(bufferName, byteSize, bufferTarget, usage);
    }

    template <typename... Args>
    static std::unique_ptr<Buffer> makeUnique(Args&&... args) {
        return std::make_unique<Buffer>(std::forward<Args>(args)...);
    }

    void destroy() {
        if (id != 0) {
            glDeleteBuffers(1, &id);
            id = 0;
        }
        size = 0;
    }

    std::size_t getSize() const {
        return size;
    }

    void bind() const {
        glBindBuffer(target, id);
    }

    void bind(GLenum customTarget) const {
        glBindBuffer(customTarget, id);
    }

    void unbind() const {
        glBindBuffer(target, 0);
    }

    void bindBase(GLuint binding, GLenum indexedTarget) const {
        bismuth::platform::bindBufferBaseCompat(indexedTarget, binding, id);
    }

    void bindBase(GLuint binding) const {
        bismuth::platform::bindBufferBaseCompat(target, binding, id);
    }

    void bindAsStorageBuffer(GLuint binding) const {
        bismuth::platform::bindBufferBaseCompat(GL_SHADER_STORAGE_BUFFER, binding, id);
    }

    void bindAsUniformBuffer(GLuint binding) const {
        bismuth::platform::bindBufferBaseCompat(GL_UNIFORM_BUFFER, binding, id);
    }

    void bindRange(GLuint binding, GLintptr offset, GLsizeiptr rangeSize, GLenum indexedTarget) const {
        bismuth::platform::bindBufferRangeCompat(indexedTarget, binding, id, offset, rangeSize);
    }

    void bindRange(GLuint binding, GLintptr offset, GLsizeiptr rangeSize) const {
        bismuth::platform::bindBufferRangeCompat(target, binding, id, offset, rangeSize);
    }

    void upload(const void* data, std::size_t byteSize, GLintptr offset = 0) const {
        if (!data || byteSize == 0 || id == 0) return;
        glBindBuffer(target, id);
        glBufferSubData(target, offset, static_cast<GLsizeiptr>(byteSize), data);
        glBindBuffer(target, 0);
    }

    template <typename T>
    void write(std::span<const T> data, GLintptr offset = 0) const {
        if (data.empty()) return;
        upload(data.data(), data.size_bytes(), offset);
    }

    template <typename T>
    void write(std::span<T> data, GLintptr offset = 0) const {
        if (data.empty()) return;
        upload(data.data(), data.size_bytes(), offset);
    }

    template <typename T>
    void write(const T& value, GLintptr offset = 0) const {
        upload(&value, sizeof(T), offset);
    }

    void* mapRange(GLintptr offset, GLsizeiptr length, GLbitfield access) const {
        if (id == 0 || length <= 0) return nullptr;
        glBindBuffer(target, id);
        return bismuth::platform::mapBufferRangeCompat(target, offset, length, access);
    }

    void* map(GLenum mode) const {
        if (id == 0 || size == 0) return nullptr;
        GLbitfield access = 0;
        if (mode == GL_READ_ONLY) {
            access = GL_MAP_READ_BIT;
        } else if (mode == GL_WRITE_ONLY) {
            access = GL_MAP_WRITE_BIT | GL_MAP_INVALIDATE_BUFFER_BIT;
        } else {
            access = GL_MAP_READ_BIT | GL_MAP_WRITE_BIT;
        }
        return mapRange(0, static_cast<GLsizeiptr>(size), access);
    }

    void* map() const {
        return map(GL_READ_WRITE);
    }

    void* mapReadWrite() const {
        return map(GL_READ_WRITE);
    }

    void* mapWriteInvalidate() const {
        return map(GL_WRITE_ONLY);
    }

    void flush(GLintptr /*offset*/ = 0, GLsizeiptr /*length*/ = 0) const {
    }

    void unmap() const {
        if (id == 0) return;
        glBindBuffer(target, id);
        bismuth::platform::unmapBufferCompat(target);
        glBindBuffer(target, 0);
    }
};
