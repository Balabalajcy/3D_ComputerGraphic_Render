// texture.h
#pragma once
#include <iostream>
#include <vector>
#include <string>
#include <cmath>
#include "geometry.h"

// 注意：STB_IMAGE_IMPLEMENTATION 将在 main.cpp 中定义，防止重复定义错误
//#include "stb_image.h"
extern "C" {
    unsigned char* stbi_load(char const* filename, int* x, int* y, int* comp, int req_comp);
    void stbi_image_free(void* retval_from_stbi_load);
}

// 纹理变换参数结构体
struct TextureTransform {
    Vec2f scale = Vec2f(1.0f, 1.0f);      // 纹理缩放 (1.0 = 原始大小)
    Vec2f offset = Vec2f(0.0f, 0.0f);     // 纹理偏移
    float rotation = 0.0f;                 // 旋转角度（弧度）
    Vec2f pivot = Vec2f(0.5f, 0.5f);      // 旋转中心 (0-1范围)
    bool repeat = true;                    // 是否平铺重复

    // 应用变换到UV坐标
    Vec2f apply(const Vec2f& uv) const {
        Vec2f transformed = uv;

        // 1. 减去旋转中心
        transformed = transformed - pivot;

        // 2. 缩放
        transformed.x /= scale.x;
        transformed.y /= scale.y;

        // 3. 旋转
        if (rotation != 0.0f) {
            float cos_r = cosf(rotation);
            float sin_r = sinf(rotation);
            float x = transformed.x * cos_r - transformed.y * sin_r;
            float y = transformed.x * sin_r + transformed.y * cos_r;
            transformed.x = x;
            transformed.y = y;
        }

        // 4. 加回旋转中心
        transformed = transformed + pivot;

        // 5. 应用偏移
        transformed = transformed + offset;

        // 6. 处理平铺
        if (repeat) {
            transformed.x = transformed.x - floorf(transformed.x);
            transformed.y = transformed.y - floorf(transformed.y);
        }
        else {
            // 夹紧模式 (clamp)
            transformed.x = fmaxf(0.0f, fminf(1.0f, transformed.x));
            transformed.y = fmaxf(0.0f, fminf(1.0f, transformed.y));
        }

        return transformed;
    }
};

class Texture {
private:
    TextureTransform transform;  // 默认变换
public:
    int width = 0, height = 0, channels = 0;
    std::vector<unsigned char> data;
    bool valid = false;

    Texture() {}
    Texture(const std::string& path) { load(path); }

    bool load(const std::string& path) {
        unsigned char* img = stbi_load(path.c_str(), &width, &height, &channels, 0);
        if (img) {
            // 强制转换为 4 通道 (RGBA) 或者 3 通道 (RGB)
            // 这里为了简单，我们保持原样，采样时处理
            data.assign(img, img + width * height * channels);
            stbi_image_free(img);
            valid = true;
            std::cout << "加载纹理成功: " << path << " (" << width << "x" << height << ")" << std::endl;
            return true;
        }
        else {
            std::cerr << "加载纹理失败: " << path << std::endl;
            valid = false;
            return false;
        }
    }

    // 设置变换参数
    void setTransform(const TextureTransform& t) {
        transform = t;
    }

    // 获取当前变换
    const TextureTransform& getTransform() const {
        return transform;
    }

    // 重置为默认变换
    void resetTransform() {
        transform = TextureTransform();
    }

    // 基础采样（使用内部变换）
    Vec3f sample(float u, float v) const {
        Vec2f uv = transform.apply(Vec2f(u, v));
        return sampleDirect(uv.x, uv.y);
    }

    // 带自定义变换的采样
    Vec3f sample(float u, float v, const TextureTransform& customTransform) const {
        Vec2f uv = customTransform.apply(Vec2f(u, v));
        return sampleDirect(uv.x, uv.y);
    }

    // 直接采样（不应用任何变换）
    Vec3f sampleDirect(float u, float v) const {
        if (!valid || data.empty()) {
            return Vec3f(1.0f, 1.0f, 1.0f); // 默认白色
        }

        // 夹紧UV坐标到[0,1]范围
        u = fmaxf(0.0f, fminf(1.0f, u));
        v = fmaxf(0.0f, fminf(1.0f, v));

        // 将UV坐标转换为像素坐标
        // 注意：纹理坐标原点通常在左上角
        float x = u * (width - 1);
        float y = v * (height - 1);

        // 双线性插值
        int x0 = static_cast<int>(floorf(x));
        int y0 = static_cast<int>(floorf(y));
        int x1 = std::min(x0 + 1, width - 1);
        int y1 = std::min(y0 + 1, height - 1);

        float x_frac = x - x0;
        float y_frac = y - y0;

        // 获取四个采样点的颜色
        Vec3f c00 = getPixel(x0, y0);
        Vec3f c10 = getPixel(x1, y0);
        Vec3f c01 = getPixel(x0, y1);
        Vec3f c11 = getPixel(x1, y1);

        // 水平插值
        Vec3f top = c00 * (1.0f - x_frac) + c10 * x_frac;
        Vec3f bottom = c01 * (1.0f - x_frac) + c11 * x_frac;

        // 垂直插值
        return top * (1.0f - y_frac) + bottom * y_frac;
    }
private:
    // 获取单个像素的颜色
    Vec3f getPixel(int x, int y) const {
        int index = (y * width + x) * channels;

        if (index + 2 >= data.size()) {
            return Vec3f(1.0f, 1.0f, 1.0f);
        }

        float r = data[index] / 255.0f;
        float g = (channels > 1) ? data[index + 1] / 255.0f : r;
        float b = (channels > 2) ? data[index + 2] / 255.0f : r;

        return Vec3f(r, g, b);
    }
};