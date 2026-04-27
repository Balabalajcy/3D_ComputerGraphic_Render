// 作业ver2.4.cpp - 纹理映射版
#define STB_IMAGE_IMPLEMENTATION // 必须在引用 stb_image.h 的地方定义一次
#define STBI_FAILURE_USERMSG
#include "stb_image.h" // 确保 texture.h 之前或内部能找到它

#include <iostream>
#include <vector>
#include <cmath>
#include <algorithm>
#include <limits>
#include <thread>
#include <atomic>
#include <random>
#include <SDL.h>
#include "geometry.h"
#include "texture.h" // 引入新写的 texture.h
#include "model.h"
#include "transform.h"

using namespace std;

static const float PI = 3.14159265359f;
static const float INF = 1e20f;
static const float EPS = 1e-4f;


// 随机数
static thread_local mt19937 generator(random_device{}());
static thread_local uniform_real_distribution<float> distribution(0.0f, 1.0f);
float random_float() { return distribution(generator); }

// 颜色转换
inline uint32_t vec3ToColor(Vec3f c) {
    c = c * 1.5f; // 简单曝光
    float r = powf(max(0.0f, c.x / (1.0f + c.x)), 1.0f / 2.2f);
    float g = powf(max(0.0f, c.y / (1.0f + c.y)), 1.0f / 2.2f);
    float b = powf(max(0.0f, c.z / (1.0f + c.z)), 1.0f / 2.2f);
    return (255 << 24) | ((int)(min(1.0f, r) * 255) << 16) |
        ((int)(min(1.0f, g) * 255) << 8) | (int)(min(1.0f, b) * 255);
}

// 数学工具
Vec3f reflect(const Vec3f& v, const Vec3f& n) { return v - n * 2.0f * v.dotProduct(n); }
Vec3f refract(const Vec3f& I, const Vec3f& N, float ior) {
    float cosi = max(-1.0f, min(1.0f, I.dotProduct(N)));
    float etai = 1.0f, etat = ior;
    Vec3f n = N;
    if (cosi < 0) { cosi = -cosi; }
    else { swap(etai, etat); n = -N; }
    float eta = etai / etat;
    float k = 1.0f - eta * eta * (1.0f - cosi * cosi);
    return k < 0 ? Vec3f(0, 0, 0) : I * eta + n * (eta * cosi - sqrtf(k));
}
/*
// 矩阵辅助
Matrix44f getScaleMatrix(float s) { return Matrix44f(s, 0, 0, 0, 0, s, 0, 0, 0, 0, s, 0, 0, 0, 0, 1); }
Matrix44f getTranslateMatrix(float x, float y, float z) { return Matrix44f(1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, x, y, z, 1); }
Matrix44f getRotateYMatrix(float deg) {
    float rad = deg * PI / 180.0f; float c = cosf(rad), s = sinf(rad);
    return Matrix44f(c, 0, s, 0, 0, 1, 0, 0, -s, 0, c, 0, 0, 0, 0, 1);
}
*/
// 场景结构
//enum LightType { LIGHT_POINT, LIGHT_DIRECTIONAL, LIGHT_AREA };
struct LightSource {
    LightType type; Vec3f pos, dir, u, v; float intensity;
    Vec3f getCenter() const { return pos; }
    Vec3f getRandomSample() const {
        if (type != LIGHT_AREA) return pos;
        return pos + u * (random_float() - 0.5f) + v * (random_float() - 0.5f);
    }
};

class Scene {
public:
    vector<Triangle> triangles;
    vector<LightSource> lights;

    // 使用指针
    Model* model;

    // 纹理管理器
    static Texture texWhiteChess, texBlackChess, texCloth, texPlant, texWall, texGround, texSkywall;

    // 静态标志，确保纹理和模型只加载一次
    static bool texturesLoaded;
    static bool modelsLoaded;

    // 模型数据缓存
    static vector<Triangle> cachedTableTriangles;
    static vector<Triangle> cachedChairTriangles;
    static vector<Triangle> cachedPlantTriangles;
    static vector<Triangle> cachedChess1Triangles;
    static vector<Triangle> cachedChess2Triangles;
    static vector<Triangle> cachedChess3Triangles;

    // 棋子的基础三角形
    static vector<Triangle> baseChess1Triangles;
    static vector<Triangle> baseChess2Triangles;
    static vector<Triangle> baseChess3Triangles;

    Scene() : model(new Model()) {
        loadTextures();
        loadModelsToCache();
    }

    ~Scene() {
        delete model;
    }

    void loadTextures() {
        // 如果纹理已经加载，直接返回
        if (texturesLoaded) {
            // cout << "纹理已加载，跳过重复加载" << endl;
            return;
        }

        cout << "正在加载纹理..." << endl;
        texWhiteChess.load("white.jpg");
        texBlackChess.load("black.jpg");
        texCloth.load("cloth.jpg");
        texPlant.load("chessplant.jpg");
        texWall.load("wall.jpg");
        texGround.load("ground.jpg");
        texSkywall.load("skywall.jpg");

        //棋盘纹理缩放
        TextureTransform plantTransform;
        plantTransform.scale = Vec2f(0.5f, 0.5f);
        plantTransform.offset = Vec2f(0.1f, 0.1f);
        texPlant.setTransform(plantTransform);

        texturesLoaded = true;
        cout << "纹理加载完成" << endl;
    }

    // 加载模型到缓存
    void loadModelsToCache() {
        if (modelsLoaded) {
            // cout << "模型已加载到缓存，跳过重复加载" << endl;
            return;
        }

        cout << "正在加载模型到缓存..." << endl;

        // 加载桌子模型
        if (model->load("table.obj")) {
            cachedTableTriangles = model->getTriangles();
            cout << "缓存桌子模型，三角形数: " << cachedTableTriangles.size() << endl;
        }

        // 加载椅子模型
        if (model->load("chair.obj")) {
            cachedChairTriangles = model->getTriangles();
            cout << "缓存椅子模型，三角形数: " << cachedChairTriangles.size() << endl;
        }

        // 加载棋盘模型
        if (model->load("chessplant.obj")) {
            cachedPlantTriangles = model->getTriangles();
            cout << "缓存棋盘模型，三角形数: " << cachedPlantTriangles.size() << endl;
        }

        // 加载棋子模型（未变换的，用于后续应用变换）
        if (model->load("chess1.obj")) {
            baseChess1Triangles = model->getTriangles();
            cout << "缓存棋子1模型，三角形数: " << baseChess1Triangles.size() << endl;
        }

        if (model->load("chess2.obj")) {
            baseChess2Triangles = model->getTriangles();
            cout << "缓存棋子2模型，三角形数: " << baseChess2Triangles.size() << endl;
        }

        if (model->load("chess3.obj")) {
            baseChess3Triangles = model->getTriangles();
            cout << "缓存棋子3模型，三角形数: " << baseChess3Triangles.size() << endl;
        }

        modelsLoaded = true;
        cout << "模型加载到缓存完成" << endl;
    }

    // 使用缓存的模型数据
    void addCachedModel(const vector<Triangle>& cachedTriangles, const Matrix44f& transform,
        const Material& material) {
        for (const auto& tri : cachedTriangles) {
            Triangle t = tri;
            t.mat = material;

            // 变换顶点
            transform.multVecMatrix(tri.v0.pos, t.v0.pos);
            transform.multVecMatrix(tri.v1.pos, t.v1.pos);
            transform.multVecMatrix(tri.v2.pos, t.v2.pos);

            // 变换法线
            transform.multDirMatrix(tri.v0.normal, t.v0.normal); t.v0.normal.normalize();
            transform.multDirMatrix(tri.v1.normal, t.v1.normal); t.v1.normal.normalize();
            transform.multDirMatrix(tri.v2.normal, t.v2.normal); t.v2.normal.normalize();

            // 更新面的法线
            Vec3f e1 = t.v1.pos - t.v0.pos;
            Vec3f e2 = t.v2.pos - t.v0.pos;
            t.faceNormal = e1.crossProduct(e2);
            t.faceNormal.normalize();

            triangles.push_back(t);
        }
    }

    // 添加棋子
    void addChessWithTransform(const vector<Triangle>& baseTriangles, const Matrix44f& transform,
        const Material& material) {
        for (const auto& tri : baseTriangles) {
            Triangle t = tri;
            t.mat = material;

            // 变换顶点
            transform.multVecMatrix(tri.v0.pos, t.v0.pos);
            transform.multVecMatrix(tri.v1.pos, t.v1.pos);
            transform.multVecMatrix(tri.v2.pos, t.v2.pos);

            // 变换法线
            transform.multDirMatrix(tri.v0.normal, t.v0.normal); t.v0.normal.normalize();
            transform.multDirMatrix(tri.v1.normal, t.v1.normal); t.v1.normal.normalize();
            transform.multDirMatrix(tri.v2.normal, t.v2.normal); t.v2.normal.normalize();

            // 更新面的法线
            Vec3f e1 = t.v1.pos - t.v0.pos;
            Vec3f e2 = t.v2.pos - t.v0.pos;
            t.faceNormal = e1.crossProduct(e2);
            t.faceNormal.normalize();

            triangles.push_back(t);
        }
    }

    // 添加四边形 
    void addQuad(const Vec3f& p0, const Vec3f& p1, const Vec3f& p2, const Vec3f& p3, const Material& mat) {
        Vec3f n1 = (p1 - p0).crossProduct(p2 - p0); n1.normalize();
        // 设置 UV: p0(0,0), p1(1,0), p2(1,1), p3(0,1)
        triangles.emplace_back(Vertex(p0, n1, Vec2f(0, 0)), Vertex(p1, n1, Vec2f(1, 0)), Vertex(p2, n1, Vec2f(1, 1)), mat);
        Vec3f n2 = (p2 - p0).crossProduct(p3 - p0); n2.normalize();
        triangles.emplace_back(Vertex(p0, n2, Vec2f(0, 0)), Vertex(p2, n2, Vec2f(1, 1)), Vertex(p3, n2, Vec2f(0, 1)), mat);
    }
};

// 在 cpp 文件中初始化静态成员
bool Scene::texturesLoaded = false;
bool Scene::modelsLoaded = false;

vector<Triangle> Scene::cachedTableTriangles;
vector<Triangle> Scene::cachedChairTriangles;
vector<Triangle> Scene::cachedPlantTriangles;
vector<Triangle> Scene::cachedChess1Triangles;
vector<Triangle> Scene::cachedChess2Triangles;
vector<Triangle> Scene::cachedChess3Triangles;

vector<Triangle> Scene::baseChess1Triangles;
vector<Triangle> Scene::baseChess2Triangles;
vector<Triangle> Scene::baseChess3Triangles;

Texture Scene::texWhiteChess;
Texture Scene::texBlackChess;
Texture Scene::texCloth;
Texture Scene::texPlant;
Texture Scene::texWall;
Texture Scene::texGround;
Texture Scene::texSkywall;

// 修改构建场景函数，添加光源管理器参数
Scene buildSceneWithChessManager(ChessTransformManager& chessManager, LightTransformManager& lightManager) {
    Scene s;

    // --- 材质定义 ---
    // 墙壁和地面
    Material matFloor("floor", Vec3f(1, 1, 1)); matFloor.map_Kd = &Scene::texGround;
    Material matWall("wall", Vec3f(1, 1, 1));   matWall.map_Kd = &Scene::texWall;
    Material matSkywall("skywall", Vec3f(1, 1, 1));   matSkywall.map_Kd = &Scene::texSkywall;
    Material matLight("light", Vec3f(1, 1, 1)); matLight.isLight = true; matLight.Ka = Vec3f(10, 10, 10);

    // 模型材质
    Material matTableGlass("glass", Vec3f(0.5f, 0.7f, 0.9f), 120.0f);
    matTableGlass.refraction = 0.5f; matTableGlass.d = 0.9f; matTableGlass.Ks = Vec3f(0.9f);
    matTableGlass.ior = 1.5f;
    Material matChairCloth("cloth", Vec3f(1, 1, 1)); matChairCloth.map_Kd = &Scene::texCloth;
    Material matChessWhite("white", Vec3f(1, 1, 1)); matChessWhite.map_Kd = &Scene::texWhiteChess;
    Material matChessBlack("black", Vec3f(1, 1, 1)); matChessBlack.map_Kd = &Scene::texBlackChess;
    Material matPlant("plant", Vec3f(1, 1, 1));      matPlant.map_Kd = &Scene::texPlant;


    // --- Cornell Box ---
    float h = 5.0;
    // 地面
    s.addQuad({ -h, -h, h }, { h, -h, h }, { h, -h, -h }, { -h, -h, -h }, matFloor);
    // 墙壁
    s.addQuad({ -h, h, h }, { -h, h, -h }, { h, h, -h }, { h, h, h }, matSkywall); // 顶
    s.addQuad({ -h, -h, -h }, { h, -h, -h }, { h, h, -h }, { -h, h, -h }, matWall); // 后
    s.addQuad({ -h, -h, h }, { -h, -h, -h }, { -h, h, -h }, { -h, h, h }, matWall); // 左
    s.addQuad({ h, -h, h }, { h, h, h }, { h, h, -h }, { h, -h, -h }, matWall); // 右
    // 灯
    s.addQuad({ -1.5f, 4.99f, -1.5f }, { -1.5f, 4.99f, 1.5f }, { 1.5f, 4.99f, 1.5f }, { 1.5f, 4.99f, -1.5f }, matLight);

    // --- 加载模型，使用缓存数据 ---
    // 1. 桌子
    Matrix44f matTable = getTranslateMatrix(0, -3.0f, 0.8) * getScaleMatrix(0.8f);
    s.addCachedModel(s.cachedTableTriangles, matTable, matTableGlass);
    cout << "加载桌子" << endl;

    // 2. 椅子 
    Matrix44f trChair = getTranslateMatrix(-1.5f, -12.0f, -4.1f) * getRotateYMatrix(-0.0f) * getScaleMatrix(0.3f);
    s.addCachedModel(s.cachedChairTriangles, trChair, matChairCloth);
    cout << "加载椅子" << endl;

    // 3. 棋盘
    Matrix44f trPlant = getTranslateMatrix(0, -2.5f, 2) * getScaleMatrix(0.8f);
    s.addCachedModel(s.cachedPlantTriangles, trPlant, matPlant);
    cout << "加载棋盘" << endl;

    // 4. 棋子
    // 设置棋子的原始位置
    float deskY = -5.1f;
    chessManager.setOriginalPosition(CHESS1, Vec3f(0.0f, deskY, 0.0f));
    chessManager.setOriginalPosition(CHESS2, Vec3f(2.5f, deskY, 1.0f));
    chessManager.setOriginalPosition(CHESS3, Vec3f(-2.5f, deskY, -1.0f));

    // 使用基础三角形和当前变换添加棋子
    s.addChessWithTransform(s.baseChess1Triangles, chessManager.getTransform(CHESS1), matChessWhite);
    s.addChessWithTransform(s.baseChess2Triangles, chessManager.getTransform(CHESS2), matChessBlack);
    s.addChessWithTransform(s.baseChess3Triangles, chessManager.getTransform(CHESS3), matChessWhite);
    cout << "加载棋子" << endl;

    // 光源
    s.lights.push_back({
        LIGHT_AREA,
        lightManager.getLightPosition(LIGHT_AREA),
        lightManager.getLightDirection(LIGHT_AREA),
        lightManager.getLightU(LIGHT_AREA),
        lightManager.getLightV(LIGHT_AREA),
        lightManager.getLightIntensity(LIGHT_AREA)
        });

    s.lights.push_back({
        LIGHT_POINT,
        lightManager.getLightPosition(LIGHT_POINT),
        lightManager.getLightDirection(LIGHT_POINT),
        lightManager.getLightU(LIGHT_POINT),
        lightManager.getLightV(LIGHT_POINT),
        lightManager.getLightIntensity(LIGHT_POINT)
        });

    s.lights.push_back({
        LIGHT_DIRECTIONAL,
        lightManager.getLightPosition(LIGHT_DIRECTIONAL),
        lightManager.getLightDirection(LIGHT_DIRECTIONAL),
        lightManager.getLightU(LIGHT_DIRECTIONAL),
        lightManager.getLightV(LIGHT_DIRECTIONAL),
        lightManager.getLightIntensity(LIGHT_DIRECTIONAL)
        });

    return s;
}

Scene buildScene() {
    ChessTransformManager chessManager;
    LightTransformManager lightManager;
    return buildSceneWithChessManager(chessManager, lightManager);
}

// --- Rasterizer ---
class Rasterizer {
    int w, h;
    vector<float> zbuffer;
    Matrix44f matView, matProj;
    Vec3f viewPos;
    Vec3f ambient = { 0.2f, 0.2f, 0.2f };

    struct VSOut { Vec3f worldPos, normal; Vec2f uv; Vec3f screenPos; }; // screenPos.z is depth

    float edgeFunction(float x0, float y0, float x1, float y1, float x2, float y2) {
        return (x2 - x0) * (y1 - y0) - (y2 - y0) * (x1 - x0);
    }

public:
    Rasterizer(int W, int H) : w(W), h(H) { zbuffer.resize(w * h); }
    void clear() { fill(zbuffer.begin(), zbuffer.end(), INF); }
    void setMatrices(const Matrix44f& v, const Matrix44f& p, const Vec3f& eye) { matView = v; matProj = p; viewPos = eye; }

    Vec3f fragmentShader(const VSOut& in, const Material& mat, const Scene& scene) {
        if (mat.isLight) return Vec3f(2, 2, 2);

        // 纹理采样
        Vec3f baseColor = mat.Kd;
        if (mat.map_Kd) {
            baseColor = mat.map_Kd->sample(in.uv.x, in.uv.y);
        }

        // 玻璃材质处理
        if (mat.refraction > 0) {
            // 设置玻璃颜色和透明度
            baseColor = Vec3f(0.7f, 0.8f, 0.9f); // 玻璃基色
            // 复制并归一化法线
            Vec3f N = in.normal;
            N.normalize();

            // 复制并归一化视线方向
            Vec3f V = viewPos - in.worldPos;
            V.normalize();

            float fresnel = 0.1f + 0.9f * powf(1.0f - max(0.0f, N.dotProduct(V)), 5.0f);

            Vec3f R = reflect(-V, N);

            // 环境反射
            Vec3f envColor = Vec3f(0.5f, 0.6f, 0.7f);

            // 镜面反射
            float spec = powf(max(0.0f, R.dotProduct(V)), mat.Ns);
            Vec3f specular = mat.Ks * spec;

            // 最终颜色：菲涅尔混合
            baseColor = baseColor * (1.0f - fresnel) + envColor * fresnel + specular;
        }

        // 计算光照
        Vec3f N = in.normal;
        N.normalize();
        Vec3f totalLight = Vec3f(0, 0, 0);

        for (const auto& light : scene.lights) {
            Vec3f L; float att = 1.0f;
            if (light.type == LIGHT_DIRECTIONAL) L = -light.dir;
            else {
                L = light.pos - in.worldPos; float d = L.length(); L.normalize();
                att = 1.0f / (1.0f + 0.05f * d + 0.01f * d * d);
            }

            float diff = max(0.0f, N.dotProduct(L));
            Vec3f V = (viewPos - in.worldPos).normalize();
            Vec3f H = (L + V).normalize();
            float spec = powf(max(0.0f, N.dotProduct(H)), mat.Ns);

            totalLight = totalLight + (baseColor * diff + Vec3f(1, 1, 1) * spec * 0.5f) * light.intensity * att;
        }

        return (baseColor * ambient + totalLight);
    }

    void drawTriangle(const Triangle& tri, const Scene& scene, vector<uint32_t>& pixels) {
        VSOut vOut[3];
        Vertex verts[3] = { tri.v0, tri.v1, tri.v2 };

        for (int i = 0; i < 3; ++i) {
            vOut[i].worldPos = verts[i].pos; // 已经是世界坐标
            vOut[i].normal = verts[i].normal;
            vOut[i].uv = verts[i].texcoord;

            Vec3f clipPos;
            // geometry.h 矩阵乘法是分步的
            Vec3f viewP; matView.multVecMatrix(verts[i].pos, viewP);
            matProj.multVecMatrix(viewP, clipPos); // clipPos 现在是 NDC (geometry.h 自动做了除以 w)

            vOut[i].screenPos.x = (clipPos.x + 1.0f) * 0.5f * w;
            vOut[i].screenPos.y = (1.0f - clipPos.y) * 0.5f * h;
            vOut[i].screenPos.z = clipPos.z; // Z 用于深度测试
        }

        // 裁剪
        if (vOut[0].screenPos.z < -1 || vOut[1].screenPos.z < -1 || vOut[2].screenPos.z < -1) return;

        // 包围盒
        int minX = max(0, (int)min({ vOut[0].screenPos.x, vOut[1].screenPos.x, vOut[2].screenPos.x }));
        int minY = max(0, (int)min({ vOut[0].screenPos.y, vOut[1].screenPos.y, vOut[2].screenPos.y }));
        int maxX = min(w - 1, (int)max({ vOut[0].screenPos.x, vOut[1].screenPos.x, vOut[2].screenPos.x }) + 1);
        int maxY = min(h - 1, (int)max({ vOut[0].screenPos.y, vOut[1].screenPos.y, vOut[2].screenPos.y }) + 1);

        float area = edgeFunction(vOut[0].screenPos.x, vOut[0].screenPos.y, vOut[1].screenPos.x, vOut[1].screenPos.y, vOut[2].screenPos.x, vOut[2].screenPos.y);
        if (area <= 0) return;

        for (int y = minY; y <= maxY; ++y) {
            for (int x = minX; x <= maxX; ++x) {
                float px = x + 0.5f, py = y + 0.5f;
                float w0 = edgeFunction(vOut[1].screenPos.x, vOut[1].screenPos.y, vOut[2].screenPos.x, vOut[2].screenPos.y, px, py);
                float w1 = edgeFunction(vOut[2].screenPos.x, vOut[2].screenPos.y, vOut[0].screenPos.x, vOut[0].screenPos.y, px, py);
                float w2 = edgeFunction(vOut[0].screenPos.x, vOut[0].screenPos.y, vOut[1].screenPos.x, vOut[1].screenPos.y, px, py);

                if (w0 >= 0 && w1 >= 0 && w2 >= 0) {
                    w0 /= area; w1 /= area; w2 /= area;
                    float z = w0 * vOut[0].screenPos.z + w1 * vOut[1].screenPos.z + w2 * vOut[2].screenPos.z;

                    if (z < zbuffer[y * w + x]) {
                        zbuffer[y * w + x] = z;

                        // 插值属性
                        VSOut in;
                        in.worldPos = vOut[0].worldPos * w0 + vOut[1].worldPos * w1 + vOut[2].worldPos * w2;
                        in.normal = vOut[0].normal * w0 + vOut[1].normal * w1 + vOut[2].normal * w2;
                        in.uv = vOut[0].uv * w0 + vOut[1].uv * w1 + vOut[2].uv * w2; // 简单的线性插值 (透视校正需要 1/z)

                        pixels[y * w + x] = vec3ToColor(fragmentShader(in, tri.mat, scene));
                    }
                }
            }
        }
    }

    void render(const Scene& scene, vector<uint32_t>& pixels) {
        clear();
        for (const auto& tri : scene.triangles) drawTriangle(tri, scene, pixels);
    }
};

// --- RayTracer (Updated for Texture) ---
struct Ray { Vec3f o, d; Ray(Vec3f _o, Vec3f _d) : o(_o), d(_d) {} };

class RayTracer {
    int w, h;
public:
    RayTracer(int W, int H) : w(W), h(H) {}

    // 返回重心坐标 u, v
    bool intersectTriangle(const Ray& r, const Triangle& tri, float& t, float& u, float& v, Vec3f& n) {
        const float _EPS = 1e-6f;
        Vec3f edge1 = tri.v1.pos - tri.v0.pos;
        Vec3f edge2 = tri.v2.pos - tri.v0.pos;
        Vec3f h = r.d.crossProduct(edge2);
        float a = edge1.dotProduct(h);
        if (a > -_EPS && a < _EPS) return false;
        float f = 1.0f / a;
        Vec3f s = r.o - tri.v0.pos;
        u = f * s.dotProduct(h);
        if (u < 0.0f || u > 1.0f) return false;
        Vec3f q = s.crossProduct(edge1);
        v = f * r.d.dotProduct(q);
        if (v < 0.0f || u + v > 1.0f) return false;
        t = f * edge2.dotProduct(q);
        if (t > _EPS) { n = tri.faceNormal; return true; }
        return false;
    }

    Vec3f trace(Ray r, const Scene& scene, int depth) {
        if (depth > 5) return Vec3f(0, 0, 0);
        float tNear = INF; const Triangle* hitTri = nullptr;
        float uNear, vNear; Vec3f nNear; bool hit = false;

        for (const auto& tri : scene.triangles) {
            float t, u, v; Vec3f n;
            if (intersectTriangle(r, tri, t, u, v, n) && t < tNear) {
                tNear = t; uNear = u; vNear = v; nNear = n; hitTri = &tri; hit = true;
            }
        }

        if (!hit) return Vec3f(0, 0, 0);
        if (hitTri->mat.isLight) return hitTri->mat.Kd * 2.0f;

        Vec3f hitPos = r.o + r.d * tNear;

        // 确保法线方向正确
        if (r.d.dotProduct(nNear) > 0) nNear = -nNear;

        // 纹理采样
        Vec3f baseColor = hitTri->mat.Kd;
        if (hitTri->mat.map_Kd) {
            float w = 1.0f - uNear - vNear;
            Vec2f uv = hitTri->v0.texcoord * w + hitTri->v1.texcoord * uNear + hitTri->v2.texcoord * vNear;
            baseColor = hitTri->mat.map_Kd->sample(uv.x, uv.y);
        }

        Vec3f color = Vec3f(0, 0, 0);

        // 玻璃材质处理
        if (hitTri->mat.refraction > 0) {
            // 菲涅尔反射
            float cosi = max(-1.0f, min(1.0f, r.d.dotProduct(nNear)));
            float etai = 1.0f, etat = hitTri->mat.ior;
            if (cosi > 0) swap(etai, etat);

            // 计算菲涅尔系数
            float sint = etai / etat * sqrtf(max(0.0f, 1.0f - cosi * cosi));
            if (sint >= 1.0f) {
                // 全反射
                Vec3f refl = reflect(r.d, nNear).normalize();
                color = trace(Ray(hitPos + nNear * EPS, refl), scene, depth + 1);
            }
            else {
                // 部分反射，部分折射
                float cost = sqrtf(max(0.0f, 1.0f - sint * sint));
                cosi = fabs(cosi);

                // 菲涅尔方程（Schlick近似）
                float R0 = ((etat - etai) / (etat + etai)) * ((etat - etai) / (etat + etai));
                float Rprob = R0 + (1.0f - R0) * powf(1.0f - cosi, 5.0f);

                // 反射
                Vec3f refl = reflect(r.d, nNear).normalize();
                Vec3f reflection = trace(Ray(hitPos + nNear * EPS, refl), scene, depth + 1);

                // 折射
                Vec3f refr = refract(r.d, nNear, hitTri->mat.ior).normalize();
                Vec3f refraction = trace(Ray(hitPos - nNear * EPS, refr), scene, depth + 1);

                // 混合
                color = reflection * Rprob + refraction * (1.0f - Rprob);
            }
            // 这会让桌子看起来更真实，阴影更淡
            Vec3f directLight = Vec3f(0, 0, 0);
            for (const auto& light : scene.lights) {
                if (light.type == LIGHT_AREA) continue;

                Vec3f L = (light.pos - hitPos);
                float d = L.length();
                L.normalize();

                // 对于玻璃材质，阴影测试应该考虑透明度
                Ray shadowRay(hitPos + nNear * EPS, L);
                bool inShadow = false;
                float shadowFactor = 1.0f; // 初始为完全不遮挡

                for (const auto& tri2 : scene.triangles) {
                    float t2, u2, v2; Vec3f n2;
                    if (intersectTriangle(shadowRay, tri2, t2, u2, v2, n2) && t2 < d) {
                        // 如果遮挡物是玻璃，部分光线通过
                        if (tri2.mat.refraction > 0) {
                            // 玻璃材质让部分光通过
                            shadowFactor *= (1.0f - tri2.mat.d * 0.9f); // 根据透明度调整
                        }
                        else {
                            // 不透明物体完全遮挡
                            inShadow = true;
                            break;
                        }
                    }
                }

                if (!inShadow) {
                    float diff = max(0.0f, nNear.dotProduct(L));
                    // 玻璃材质的漫反射应该很弱，主要是折射
                    float glassDiff = diff * 0.2f; // 玻璃的漫反射很弱
                    directLight = directLight + baseColor * glassDiff * light.intensity *
                        (1.0f / (1.0f + 0.1f * d)) * shadowFactor;
                }
            }
            color = color * 0.9f + directLight * 0.1f;
        }
        else {
            // 普通材质：计算直接光照
            for (const auto& light : scene.lights) {
                if (light.type == LIGHT_AREA) continue;

                // 阴影测试
                Vec3f L = (light.pos - hitPos);
                float d = L.length();
                L.normalize();

                // 简单阴影射线
                Ray shadowRay(hitPos + nNear * EPS, L);
                bool inShadow = false;
                for (const auto& tri2 : scene.triangles) {
                    float t2, u2, v2; Vec3f n2;
                    if (intersectTriangle(shadowRay, tri2, t2, u2, v2, n2) && t2 < d) {
                        inShadow = true;
                        break;
                    }
                }

                if (!inShadow) {
                    float diff = max(0.0f, nNear.dotProduct(L));
                    color = color + baseColor * diff * light.intensity * (1.0f / (1.0f + 0.1f * d));
                }
            }
        }

        return color;
    }

    void render(const Scene& scene, const Vec3f& eye, const Vec3f& target, const Vec3f& up, float fov, vector<uint32_t>& pixels) {
        int numThreads = thread::hardware_concurrency(); vector<thread> threads; atomic<int> scanline(0);
        float scale = tanf(fov * 0.5f * PI / 180.0f); float aspect = (float)w / h;
        Vec3f wD = (eye - target).normalize(), uD = up.crossProduct(wD).normalize(), vD = wD.crossProduct(uD);

        auto worker = [&]() {
            while (true) {
                int y = scanline.fetch_add(1); if (y >= h) break;
                for (int x = 0; x < w; ++x) {
                    float px = (2.0f * (x + 0.5f) / w - 1.0f) * aspect * scale;
                    float py = (1.0f - 2.0f * (y + 0.5f) / h) * scale;
                    Vec3f dir = (uD * px + vD * py - wD).normalize();
                    pixels[y * w + x] = vec3ToColor(trace(Ray(eye, dir), scene, 0));
                }
            }
            };
        for (int i = 0; i < numThreads; ++i) threads.emplace_back(worker);
        for (auto& t : threads) t.join();
    }
};

//光线追踪多角度摄像机结构体
struct CameraView {
    std::string name;
    Vec3f position;
    Vec3f target;
    Vec3f up;
    float fov;

    CameraView(const std::string& n, const Vec3f& pos, const Vec3f& tgt, const Vec3f& u, float f)
        : name(n), position(pos), target(tgt), up(u), fov(f) {
    }
};

// 摄像机管理
class CameraManager {
private:
    std::vector<CameraView> views;
    int currentViewIndex = 0;

public:
    CameraManager() {
        // 预设三个视角
        // 视角1：正面全景
        views.emplace_back("全景视角",
            Vec3f(0, 0, 14.5f),  // 位置
            Vec3f(0, 0, 0),      // 目标
            Vec3f(0, 1, 0),      // 向上向量
            39.0f);              // 视场角

        // 视角2：侧面特写
        views.emplace_back("侧面特写",
            Vec3f(3, 1, 5),    // 从右上方看
            Vec3f(0, -2, 0),     // 看向中心下方
            Vec3f(0, 1, 0),
            50.0f);

        // 视角3：俯视视角
        views.emplace_back("俯视视角",
            Vec3f(0, 4, 0),     // 正上方
            Vec3f(0, -2, 0),      // 垂直向下看
            Vec3f(0, 0, -1),     // 调整向上向量
            60.0f);
    }

    // 切换到下一个视角
    void nextView() {
        currentViewIndex = (currentViewIndex + 1) % views.size();
        cout << "切换到视角: " << views[currentViewIndex].name << endl;
    }

    // 获取当前视角
    const CameraView& getCurrentView() const {
        return views[currentViewIndex];
    }

    // 获取当前视角索引
    int getCurrentIndex() const {
        return currentViewIndex;
    }

    // 获取视角名称
    std::string getCurrentViewName() const {
        return views[currentViewIndex].name;
    }

    // 打印当前状态
    void printStatus() const {
        cout << "当前视角: " << views[currentViewIndex].name
            << " (索引: " << currentViewIndex + 1 << "/" << views.size() << ")" << endl;
        cout << "  位置: (" << views[currentViewIndex].position.x << ", "
            << views[currentViewIndex].position.y << ", "
            << views[currentViewIndex].position.z << ")" << endl;
        cout << "  目标: (" << views[currentViewIndex].target.x << ", "
            << views[currentViewIndex].target.y << ", "
            << views[currentViewIndex].target.z << ")" << endl;
    }
};

// 在main函数开始处
int main(int argc, char** argv) {
    if (SDL_Init(SDL_INIT_VIDEO) < 0) return 1;
    const int W = 640, H = 480;
    SDL_Window* w = SDL_CreateWindow("Cornell Box",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        W, H, SDL_WINDOW_SHOWN);
    SDL_Renderer* r = SDL_CreateRenderer(w, -1, SDL_RENDERER_ACCELERATED);
    SDL_Texture* t = SDL_CreateTexture(r, SDL_PIXELFORMAT_ARGB8888,
        SDL_TEXTUREACCESS_STREAMING, W, H);
    vector<uint32_t> pix(W * H, 0);

    // 创建棋子变换管理器
    ChessTransformManager chessManager;
    // 创建光源变换管理器
    LightTransformManager lightManager;
    // 创建视角管理器
    CameraManager cameraManager;

    // 构建场景
    Scene scene = buildSceneWithChessManager(chessManager, lightManager);

    Rasterizer rasterizer(W, H);
    RayTracer raytracer(W, H);

    // 摄像机参数
    Vec3f camPos(0, 0, 14.5f), camTarget(0, 0, 0), camUp(0, 1, 0);
    int mode = 1;
    bool run = true, dirty = true;
    bool clearPixels = true;

    // 打印控制说明
    chessManager.printStatus();
    lightManager.printStatus();

    while (run) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT || (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE)) {
                run = false;
            }

            if (e.type == SDL_KEYDOWN) {
                bool sceneChanged = false; // 标记场景是否被改变

                // 模式切换
                if (e.key.keysym.sym == SDLK_1) {
                    mode = 1;
                    dirty = true;
                    clearPixels = true;
                }
                if (e.key.keysym.sym == SDLK_2) {
                    mode = 2;
                    dirty = true;
                }

                //视角切换键
                if (e.key.keysym.sym == SDLK_p) {
                    cameraManager.nextView();
                    dirty = true;  // 标记需要重新渲染
                    // 只在光线追踪模式下更新标题
                    if (mode == 2) {
                        char title[256];
                        snprintf(title, sizeof(title),
                            "RayTracer - View: %s (key_P to change)",
                            cameraManager.getCurrentViewName().c_str());
                        SDL_SetWindowTitle(w, title);
                    }
                }

                // 光源控制 - 只在光栅化模式下有效
                if (mode == 1) {
                    // 切换光源操作对象
                    if (e.key.keysym.sym == SDLK_o) {
                        lightManager.nextLight();
                        sceneChanged = true;
                    }

                    // 光源移动控制
                    if (e.key.keysym.sym == SDLK_j) {
                        // J: 远离摄像机（沿Z轴正方向）
                        lightManager.moveCurrentLight(0, 0, lightManager.getMoveSpeed());
                        sceneChanged = true;
                    }
                    if (e.key.keysym.sym == SDLK_b) {
                        // B: 往左（沿X轴负方向）
                        lightManager.moveCurrentLight(-lightManager.getMoveSpeed(), 0, 0);
                        sceneChanged = true;
                    }
                    if (e.key.keysym.sym == SDLK_n) {
                        // N: 靠近摄像机（沿Z轴负方向）
                        lightManager.moveCurrentLight(0, 0, -lightManager.getMoveSpeed());
                        sceneChanged = true;
                    }
                    if (e.key.keysym.sym == SDLK_m) {
                        // M: 往右（沿X轴正方向）
                        lightManager.moveCurrentLight(lightManager.getMoveSpeed(), 0, 0);
                        sceneChanged = true;
                    }
                    if (e.key.keysym.sym == SDLK_h) {
                        // H: 上升（沿Y轴正方向）
                        lightManager.moveCurrentLight(0, lightManager.getMoveSpeed(), 0);
                        sceneChanged = true;
                    }
                    if (e.key.keysym.sym == SDLK_k) {
                        // K: 下降（沿Y轴负方向）
                        lightManager.moveCurrentLight(0, -lightManager.getMoveSpeed(), 0);
                        sceneChanged = true;
                    }

                    // 亮度调整
                    if (e.key.keysym.sym == SDLK_f) {
                        // F: 增强亮度
                        lightManager.adjustCurrentLightIntensity(lightManager.getIntensitySpeed());
                        sceneChanged = true;
                    }
                    if (e.key.keysym.sym == SDLK_g) {
                        // G: 减小亮度
                        lightManager.adjustCurrentLightIntensity(-lightManager.getIntensitySpeed());
                        sceneChanged = true;
                    }
                }

                // 棋子选择快捷键
                if (e.key.keysym.sym == SDLK_1 && (SDL_GetModState() & KMOD_SHIFT)) {
                    // Shift+1 选择棋子1
                    chessManager.selectChess(CHESS1);
                    sceneChanged = true;
                }
                if (e.key.keysym.sym == SDLK_2 && (SDL_GetModState() & KMOD_SHIFT)) {
                    // Shift+2 选择棋子2
                    chessManager.selectChess(CHESS2);
                    sceneChanged = true;
                }
                if (e.key.keysym.sym == SDLK_3 && (SDL_GetModState() & KMOD_SHIFT)) {
                    // Shift+3 选择棋子3
                    chessManager.selectChess(CHESS3);
                    sceneChanged = true;
                }

                // 直接数字键选择棋子（普通按下）
                if (e.key.keysym.sym == SDLK_1 && !(SDL_GetModState() & KMOD_SHIFT)) {
                    // 普通1键 - 模式切换，已经在上面处理
                }
                else if (e.key.keysym.sym == SDLK_2 && !(SDL_GetModState() & KMOD_SHIFT)) {
                    // 普通2键 - 模式切换，已经在上面处理
                }
                else if (e.key.keysym.sym == SDLK_3) {
                    // 普通3键选择棋子3
                    chessManager.selectChess(CHESS3);
                    sceneChanged = true;
                }

                // 棋子切换键
                if (e.key.keysym.sym == SDLK_i) {
                    chessManager.nextChess();
                    sceneChanged = true;
                }

                // 棋子移动控制
                if (e.key.keysym.sym == SDLK_UP) {
                    // 向前移动
                    chessManager.moveCurrentChess(0, 0, -chessManager.getMoveSpeed());
                    sceneChanged = true;
                }
                if (e.key.keysym.sym == SDLK_DOWN) {
                    // 向后移动
                    chessManager.moveCurrentChess(0, 0, chessManager.getMoveSpeed());
                    sceneChanged = true;
                }
                if (e.key.keysym.sym == SDLK_LEFT) {
                    // 向左移动
                    chessManager.moveCurrentChess(-chessManager.getMoveSpeed(), 0, 0);
                    sceneChanged = true;
                }
                if (e.key.keysym.sym == SDLK_RIGHT) {
                    // 向右移动
                    chessManager.moveCurrentChess(chessManager.getMoveSpeed(), 0, 0);
                    sceneChanged = true;
                }

                // 垂直移动
                if (e.key.keysym.sym == SDLK_PAGEUP) {
                    // 向上移动
                    chessManager.moveCurrentChess(0, chessManager.getMoveSpeed(), 0);
                    sceneChanged = true;
                }
                if (e.key.keysym.sym == SDLK_PAGEDOWN) {
                    // 向下移动
                    chessManager.moveCurrentChess(0, -chessManager.getMoveSpeed(), 0);
                    sceneChanged = true;
                }

                // 棋子旋转
                if (e.key.keysym.sym == SDLK_j) {
                    // 左旋
                    chessManager.rotateCurrentChess(-chessManager.getRotateSpeed());
                    sceneChanged = true;
                }
                if (e.key.keysym.sym == SDLK_l) {
                    // 右旋
                    chessManager.rotateCurrentChess(chessManager.getRotateSpeed());
                    sceneChanged = true;
                }

                // 重置功能
                if (e.key.keysym.sym == SDLK_r) {
                    if (SDL_GetModState() & KMOD_SHIFT) {
                        // Shift+R: 重置所有棋子
                        chessManager.resetAllChess();
                    }
                    else {
                        // R: 重置当前棋子
                        chessManager.resetCurrentChess();
                    }
                    sceneChanged = true;
                }

                // 摄像机移动控制 - 只在光栅化模式下有效
                if (mode == 1) {
                    if (e.key.keysym.sym == SDLK_w) {
                        camPos.z -= 0.5f;
                        dirty = true;
                        clearPixels = true;
                    }
                    if (e.key.keysym.sym == SDLK_s) {
                        camPos.z += 0.5f;
                        dirty = true;
                        clearPixels = true;
                    }
                    if (e.key.keysym.sym == SDLK_a) {
                        camPos.x -= 0.5f;
                        dirty = true;
                        clearPixels = true;
                    }
                    if (e.key.keysym.sym == SDLK_d) {
                        camPos.x += 0.5f;
                        dirty = true;
                        clearPixels = true;
                    }
                    if (e.key.keysym.sym == SDLK_q) {
                        camPos.y += 0.5f;
                        dirty = true;
                        clearPixels = true;
                    }
                    if (e.key.keysym.sym == SDLK_e) {
                        camPos.y -= 0.5f;
                        dirty = true;
                        clearPixels = true;
                    }
                }

                // 如果场景被改变，重新构建场景
                if (sceneChanged) {
                    scene = buildSceneWithChessManager(chessManager, lightManager);
                    dirty = true;
                    clearPixels = true;
                }
            }
        }

        if (dirty) {
            if (mode == 1) {
                // 清除像素缓冲区
                if (clearPixels) {
                    fill(pix.begin(), pix.end(), 0);
                    clearPixels = false;
                }

                // 构建视图矩阵
                Matrix44f view;
                Vec3f z = (camPos - camTarget).normalize();
                Vec3f x = camUp.crossProduct(z).normalize();
                Vec3f y = z.crossProduct(x);

                view.x[0][0] = x.x; view.x[0][1] = y.x; view.x[0][2] = z.x;
                view.x[1][0] = x.y; view.x[1][1] = y.y; view.x[1][2] = z.y;
                view.x[2][0] = x.z; view.x[2][1] = y.z; view.x[2][2] = z.z;
                view.x[3][0] = -x.dotProduct(camPos);
                view.x[3][1] = -y.dotProduct(camPos);
                view.x[3][2] = -z.dotProduct(camPos);

                // 投影矩阵
                float fov = 39.0f, asp = (float)W / H, n = 0.1f, f = 100.0f,
                    th = tanf(fov * 0.5f * PI / 180.0f);
                Matrix44f proj;
                proj.x[0][0] = 1.0f / (asp * th);
                proj.x[1][1] = 1.0f / th;
                proj.x[2][2] = -(f + n) / (f - n);
                proj.x[2][3] = -1.0f;
                proj.x[3][2] = -(2 * f * n) / (f - n);
                proj.x[3][3] = 0.0f;

                rasterizer.setMatrices(view, proj, camPos);
                rasterizer.render(scene, pix);

                // 更新窗口标题
                char title[256];
                snprintf(title, sizeof(title),
                    "Rasterization - Camera: (%.1f, %.1f, %.1f) | Choose: %s | Light: %s",
                    camPos.x, camPos.y, camPos.z,
                    chessManager.getChessName(chessManager.getCurrentChess()).c_str(),
                    lightManager.getCurrentLightName().c_str());
                SDL_SetWindowTitle(w, title);
            }
            else {
                // 光线追踪模式使用固定相机
                const CameraView& currentView = cameraManager.getCurrentView();
                raytracer.render(scene,
                    currentView.position,   // 使用视角的位置
                    currentView.target,     // 使用视角的目标
                    currentView.up,         // 使用视角的向上向量
                    currentView.fov,        // 使用视角的视场角
                    pix);

                // 更新窗口标题显示当前视角
                char title[256];
                snprintf(title, sizeof(title),
                    "RayTracer - View: %s (key_P to change)",
                    cameraManager.getCurrentViewName().c_str());
                SDL_SetWindowTitle(w, title);
            }

            SDL_UpdateTexture(t, NULL, pix.data(), W * 4);
            SDL_RenderClear(r);
            SDL_RenderCopy(r, t, NULL, NULL);
            SDL_RenderPresent(r);
            dirty = false;
        }
        SDL_Delay(16);
    }

    SDL_DestroyTexture(t);
    SDL_DestroyRenderer(r);
    SDL_DestroyWindow(w);
    SDL_Quit();
    return 0;
}
