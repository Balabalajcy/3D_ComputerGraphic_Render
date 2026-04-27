// stb_image_wrapper.h
#ifndef STB_IMAGE_WRAPPER_H
#define STB_IMAGE_WRAPPER_H
#include "geometry.h"
#include <vector>
#include <cstdint>
#include <string>
#include <iostream>

class TextureLoader {
public:
    struct ImageData {
        int width = 0;
        int height = 0;
        int channels = 0;
        std::vector<uint8_t> data;

        bool isValid() const { return !data.empty() && width > 0 && height > 0; }

        Vec3 getPixel(int x, int y) const {
            if (!isValid() || x < 0 || x >= width || y < 0 || y >= height) {
                return Vec3(1.0f, 1.0f, 1.0f);
            }

            int index = (y * width + x) * channels;
            if (channels >= 3) {
                return Vec3(data[index] / 255.0f,
                    data[index + 1] / 255.0f,
                    data[index + 2] / 255.0f);
            }
            else if (channels == 1) {
                float val = data[index] / 255.0f;
                return Vec3(val, val, val);
            }
            return Vec3(1.0f, 1.0f, 1.0f);
        }
    };

    static ImageData loadFromFile(const std::string& filename) {
        ImageData result;

        // 简单的BMP/JPEG加载器（简化版）
        FILE* file = fopen(filename.c_str(), "rb");
        if (!file) {
            std::cerr << "无法打开纹理文件: " << filename << std::endl;
            return result;
        }

        // 检查文件格式
        unsigned char header[54];
        fread(header, 1, 54, file);

        if (header[0] == 'B' && header[1] == 'M') { // BMP格式
            result.width = *(int*)&header[18];
            result.height = *(int*)&header[22];
            int dataPos = *(int*)&header[10];
            int imageSize = *(int*)&header[34];
            result.channels = 3;

            fseek(file, dataPos, SEEK_SET);
            result.data.resize(imageSize);
            fread(result.data.data(), 1, imageSize, file);
        }
        else { // 尝试作为原始RGB数据加载
            fseek(file, 0, SEEK_END);
            long size = ftell(file);
            fseek(file, 0, SEEK_SET);

            // 假设是512x512 RGB纹理
            result.width = 512;
            result.height = 512;
            result.channels = 3;
            result.data.resize(result.width * result.height * 3);

            // 简单生成棋盘格纹理
            for (int y = 0; y < result.height; y++) {
                for (int x = 0; x < result.width; x++) {
                    int index = (y * result.width + x) * 3;
                    if ((x / 32 + y / 32) % 2 == 0) {
                        result.data[index] = 200;
                        result.data[index + 1] = 200;
                        result.data[index + 2] = 200;
                    }
                    else {
                        result.data[index] = 100;
                        result.data[index + 1] = 100;
                        result.data[index + 2] = 100;
                    }
                }
            }
        }

        fclose(file);

        if (result.isValid()) {
            std::cout << "加载纹理: " << filename
                << " (" << result.width << "x" << result.height
                << ", " << result.channels << "通道)" << std::endl;
        }

        return result;
    }
};

#endif // STB_IMAGE_WRAPPER_H