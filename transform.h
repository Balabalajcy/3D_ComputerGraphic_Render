// transform.h
#ifndef TRANSFORM_H
#define TRANSFORM_H

#include "geometry.h"
#include <iostream>
#include <string>

// 定义 PI
#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

// 变换对象枚举三个棋子
enum TransformTarget {
    CHESS1 = 0,
    CHESS2 = 1,
    CHESS3 = 2,
    NUM_TARGETS = 3
};

// 光源类型枚举
enum LightType {
    LIGHT_POINT = 0,
    LIGHT_AREA = 1,
    LIGHT_DIRECTIONAL = 2,
    NUM_LIGHTS = 3
};

// 辅助函数：缩放矩阵
inline Matrix44f getScaleMatrix(float s) {
    return Matrix44f(s, 0, 0, 0,
        0, s, 0, 0,
        0, 0, s, 0,
        0, 0, 0, 1);
}

// 辅助函数：缩放矩阵,三个轴向分别缩放
inline Matrix44f getScaleMatrix(float sx, float sy, float sz) {
    return Matrix44f(sx, 0, 0, 0,
        0, sy, 0, 0,
        0, 0, sz, 0,
        0, 0, 0, 1);
}

// 辅助函数：平移矩阵
inline Matrix44f getTranslateMatrix(float x, float y, float z) {
    return Matrix44f(1, 0, 0, 0,
        0, 1, 0, 0,
        0, 0, 1, 0,
        x, y, z, 1);
}

// 辅助函数：绕Y轴旋转矩阵
inline Matrix44f getRotateYMatrix(float deg) {
    float rad = deg * M_PI / 180.0f;
    float c = cosf(rad), s = sinf(rad);
    return Matrix44f(c, 0, s, 0,
        0, 1, 0, 0,
        -s, 0, c, 0,
        0, 0, 0, 1);
}

// 辅助函数：绕X轴旋转矩阵
inline Matrix44f getRotateXMatrix(float deg) {
    float rad = deg * M_PI / 180.0f;
    float c = cosf(rad), s = sinf(rad);
    return Matrix44f(1, 0, 0, 0,
        0, c, -s, 0,
        0, s, c, 0,
        0, 0, 0, 1);
}

// 辅助函数：绕Z轴旋转矩阵
inline Matrix44f getRotateZMatrix(float deg) {
    float rad = deg * M_PI / 180.0f;
    float c = cosf(rad), s = sinf(rad);
    return Matrix44f(c, -s, 0, 0,
        s, c, 0, 0,
        0, 0, 1, 0,
        0, 0, 0, 1);
}

// 光源变换管理器类
class LightTransformManager {
private:
    // 当前选中的光源
    LightType currentLight;

    // 光源的位置/方向偏移
    Vec3f lightPositions[NUM_LIGHTS];
    Vec3f lightDirections[NUM_LIGHTS];

    // 光源的亮度
    float lightIntensities[NUM_LIGHTS];

    // 面光源的UV向量
    Vec3f lightU[NUM_LIGHTS];
    Vec3f lightV[NUM_LIGHTS];

    // 移动速度
    float moveSpeed;
    // 亮度调整速度
    float intensitySpeed;

public:
    LightTransformManager() : currentLight(LIGHT_POINT), moveSpeed(0.5f), intensitySpeed(0.5f) {
        // 初始化光源位置
        // 面光源
        lightPositions[LIGHT_AREA] = Vec3f(0, 4.95f, 0);
        lightDirections[LIGHT_AREA] = Vec3f(0, -1, 0);
        lightU[LIGHT_AREA] = Vec3f(3.0f, 0, 0);
        lightV[LIGHT_AREA] = Vec3f(0, 0, 3.0f);
        lightIntensities[LIGHT_AREA] = 8.0f;

        // 点光源
        lightPositions[LIGHT_POINT] = Vec3f(-3.0f, 3.0f, 3.0f);
        lightDirections[LIGHT_POINT] = Vec3f(0, -1, 0);
        lightU[LIGHT_POINT] = Vec3f(0, 0, 0);
        lightV[LIGHT_POINT] = Vec3f(0, 0, 0);
        lightIntensities[LIGHT_POINT] = 4.0f;

        // 方向光源
        lightPositions[LIGHT_DIRECTIONAL] = Vec3f(0, 0, 0); // 方向光源没有位置
        lightDirections[LIGHT_DIRECTIONAL] = Vec3f(-0.5f, -0.7f, 0.5f);
        lightU[LIGHT_DIRECTIONAL] = Vec3f(0, 0, 0);
        lightV[LIGHT_DIRECTIONAL] = Vec3f(0, 0, 0);
        lightIntensities[LIGHT_DIRECTIONAL] = 2.0f;
    }

    // 切换到下一个光源
    void nextLight() {
        currentLight = static_cast<LightType>((static_cast<int>(currentLight) + 1) % NUM_LIGHTS);
        std::cout << "当前选中: " << getLightName(currentLight) << std::endl;
    }

    // 获取当前选中的光源
    LightType getCurrentLight() const {
        return currentLight;
    }

    // 获取光源名称
    std::string getLightName(LightType light) const {
        switch (light) {
        case LIGHT_POINT: return "点光源";
        case LIGHT_AREA: return "面光源";
        case LIGHT_DIRECTIONAL: return "方向光源";
        default: return "未知光源";
        }
    }

    // 获取当前光源的名称
    std::string getCurrentLightName() const {
        return getLightName(currentLight);
    }

    // 移动当前光源
    void moveCurrentLight(float dx, float dy, float dz) {
        // 方向光源不能移动位置，只能调整方向
        if (currentLight == LIGHT_DIRECTIONAL) {
            // 调整方向光源的方向
            lightDirections[currentLight].x += dx * 0.1f;
            lightDirections[currentLight].y += dy * 0.1f;
            lightDirections[currentLight].z += dz * 0.1f;
            lightDirections[currentLight].normalize();

            std::cout << "调整 " << getLightName(currentLight)
                << " 方向为: (" << lightDirections[currentLight].x
                << ", " << lightDirections[currentLight].y
                << ", " << lightDirections[currentLight].z << ")" << std::endl;
        }
        else {
            // 移动点光源和面光源的位置
            lightPositions[currentLight].x += dx;
            lightPositions[currentLight].y += dy;
            lightPositions[currentLight].z += dz;

            std::cout << "移动 " << getLightName(currentLight)
                << " 到: (" << lightPositions[currentLight].x
                << ", " << lightPositions[currentLight].y
                << ", " << lightPositions[currentLight].z << ")" << std::endl;
        }
    }

    // 调整当前光源亮度
    void adjustCurrentLightIntensity(float delta) {
        lightIntensities[currentLight] += delta;
        if (lightIntensities[currentLight] < 0.1f) {
            lightIntensities[currentLight] = 0.1f;
        }

        std::cout << "调整 " << getLightName(currentLight)
            << " 亮度为: " << lightIntensities[currentLight] << std::endl;
    }

    // 获取光源数据
    Vec3f getLightPosition(LightType light) const {
        return lightPositions[light];
    }

    Vec3f getLightDirection(LightType light) const {
        return lightDirections[light];
    }

    Vec3f getLightU(LightType light) const {
        return lightU[light];
    }

    Vec3f getLightV(LightType light) const {
        return lightV[light];
    }

    float getLightIntensity(LightType light) const {
        return lightIntensities[light];
    }

    // 设置移动速度
    void setMoveSpeed(float speed) { moveSpeed = speed; }
    float getMoveSpeed() const { return moveSpeed; }

    // 设置亮度调整速度
    void setIntensitySpeed(float speed) { intensitySpeed = speed; }
    float getIntensitySpeed() const { return intensitySpeed; }

    // 打印当前状态
    void printStatus() const {
        std::cout << "\n===== 光源控制状态 =====" << std::endl;
        std::cout << "当前选中: " << getLightName(currentLight) << std::endl;

        for (int i = 0; i < NUM_LIGHTS; i++) {
            LightType light = static_cast<LightType>(i);
            std::cout << getLightName(light);

            if (light == LIGHT_DIRECTIONAL) {
                std::cout << " - 方向: (" << lightDirections[light].x
                    << ", " << lightDirections[light].y
                    << ", " << lightDirections[light].z
                    << "), 亮度: " << lightIntensities[light] << std::endl;
            }
            else {
                std::cout << " - 位置: (" << lightPositions[light].x
                    << ", " << lightPositions[light].y
                    << ", " << lightPositions[light].z
                    << "), 亮度: " << lightIntensities[light] << std::endl;
            }
        }

        std::cout << "控制说明:" << std::endl;
        std::cout << "  O键: 切换选中光源" << std::endl;
        std::cout << "  J/B/N/M键: 移动当前光源 (J远离, B左, N靠近, M右)" << std::endl;
        std::cout << "  H/K键: 上升/下降" << std::endl;
        std::cout << "  F/G键: 增强/减小亮度" << std::endl;
        std::cout << "=========================\n" << std::endl;
    }
};

// 棋子变换管理器类
class ChessTransformManager {
private:
    // 当前选中的棋子
    TransformTarget currentChess;

    // 棋子的位置偏移（相对于原始位置）
    Vec3f chessOffsets[NUM_TARGETS];

    // 棋子的旋转角度（绕Y轴）
    float chessRotations[NUM_TARGETS];

    // 原始位置（在场景构建时设置）
    Vec3f originalPositions[NUM_TARGETS];

    // 移动速度
    float moveSpeed;
    float rotateSpeed;

public:
    ChessTransformManager() : currentChess(CHESS1), moveSpeed(0.5f), rotateSpeed(15.0f) {
        // 初始化所有偏移和旋转为0
        for (int i = 0; i < NUM_TARGETS; i++) {
            chessOffsets[i] = Vec3f(0, 0, 0);
            chessRotations[i] = 0.0f;
            originalPositions[i] = Vec3f(0, 0, 0);
        }
    }

    // 设置棋子的原始位置
    void setOriginalPosition(TransformTarget chess, const Vec3f& position) {
        if (chess >= 0 && chess < NUM_TARGETS) {
            originalPositions[chess] = position;
        }
    }

    // 获取棋子的当前变换矩阵
    Matrix44f getTransform(TransformTarget chess) const {
        if (chess >= 0 && chess < NUM_TARGETS) {
            // 先平移（原始位置 + 偏移）
            Matrix44f translate = getTranslateMatrix(
                originalPositions[chess].x + chessOffsets[chess].x,
                originalPositions[chess].y + chessOffsets[chess].y,
                originalPositions[chess].z + chessOffsets[chess].z
            );

            // 再旋转（绕Y轴）
            Matrix44f rotate = getRotateYMatrix(chessRotations[chess]);

            // 缩放固定为原始大小
            float chessScale = 0.3f; // 与buildScene中的一致
            Matrix44f scale = getScaleMatrix(chessScale);

            // 组合变换：先缩放，再旋转，最后平移
            return translate * rotate * scale;
        }
        return Matrix44f();
    }

    // 获取当前选中的棋子
    TransformTarget getCurrentChess() const {
        return currentChess;
    }

    // 切换到下一个棋子
    void nextChess() {
        currentChess = static_cast<TransformTarget>((static_cast<int>(currentChess) + 1) % NUM_TARGETS);
        std::cout << "当前选中: " << getChessName(currentChess) << std::endl;
    }

    // 直接选择棋子
    void selectChess(TransformTarget chess) {
        if (chess >= 0 && chess < NUM_TARGETS) {
            currentChess = chess;
            std::cout << "选中: " << getChessName(currentChess) << std::endl;
        }
    }

    // 移动当前棋子
    void moveCurrentChess(float dx, float dy, float dz) {
        chessOffsets[currentChess].x += dx;
        chessOffsets[currentChess].y += dy;
        chessOffsets[currentChess].z += dz;

        std::cout << "移动 " << getChessName(currentChess)
            << " 到: (" << originalPositions[currentChess].x + chessOffsets[currentChess].x
            << ", " << originalPositions[currentChess].y + chessOffsets[currentChess].y
            << ", " << originalPositions[currentChess].z + chessOffsets[currentChess].z << ")" << std::endl;
    }

    // 旋转当前棋子（绕Y轴）
    void rotateCurrentChess(float degrees) {
        chessRotations[currentChess] += degrees;

        // 保持在0-360度范围内
        while (chessRotations[currentChess] >= 360.0f) chessRotations[currentChess] -= 360.0f;
        while (chessRotations[currentChess] < 0) chessRotations[currentChess] += 360.0f;

        std::cout << "旋转 " << getChessName(currentChess)
            << ": " << chessRotations[currentChess] << " 度" << std::endl;
    }

    // 重置当前棋子到原始位置
    void resetCurrentChess() {
        chessOffsets[currentChess] = Vec3f(0, 0, 0);
        chessRotations[currentChess] = 0.0f;
        std::cout << "重置 " << getChessName(currentChess) << " 到原始位置" << std::endl;
    }

    // 重置所有棋子到原始位置
    void resetAllChess() {
        for (int i = 0; i < NUM_TARGETS; i++) {
            chessOffsets[i] = Vec3f(0, 0, 0);
            chessRotations[i] = 0.0f;
        }
        std::cout << "重置所有棋子到原始位置" << std::endl;
    }

    // 获取棋子名称
    std::string getChessName(TransformTarget chess) const {
        switch (chess) {
        case CHESS1: return "白棋1";
        case CHESS2: return "黑棋";
        case CHESS3: return "白棋2";
        default:     return "未知棋子";
        }
    }

    // 获取当前棋子的名称
    std::string getCurrentChessName() const {
        return getChessName(currentChess);
    }

    // 打印当前状态
    void printStatus() const {
        std::cout << "\n===== 棋子控制状态 =====" << std::endl;
        std::cout << "当前选中: " << getChessName(currentChess) << std::endl;

        for (int i = 0; i < NUM_TARGETS; i++) {
            TransformTarget chess = static_cast<TransformTarget>(i);
            Vec3f currentPos = originalPositions[chess] + chessOffsets[chess];
            std::cout << getChessName(chess) << " - 位置: ("
                << currentPos.x << ", " << currentPos.y << ", " << currentPos.z
                << "), 旋转: " << chessRotations[chess] << " 度" << std::endl;
        }
        std::cout << "控制说明:" << std::endl;
        std::cout << "  I键: 切换选中棋子" << std::endl;
        std::cout << "  方向键: 移动当前棋子" << std::endl;
        std::cout << "  J/L键: 旋转当前棋子" << std::endl;
        std::cout << "  R键: 重置当前棋子" << std::endl;
        std::cout << "  Shift+R: 重置所有棋子" << std::endl;
        std::cout << "  数字键1-3: 直接选择棋子" << std::endl;
        std::cout << "=========================\n" << std::endl;
    }

    // 设置移动速度
    void setMoveSpeed(float speed) { moveSpeed = speed; }
    float getMoveSpeed() const { return moveSpeed; }

    // 设置旋转速度
    void setRotateSpeed(float speed) { rotateSpeed = speed; }
    float getRotateSpeed() const { return rotateSpeed; }
};

#endif // TRANSFORM_H
