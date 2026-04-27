// model.h
#pragma once
#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <map>
#include "geometry.h"
#include "texture.h" // 包含纹理定义

struct Material {
    std::string name;
    Vec3f Ka, Kd, Ks;
    float Ns, d;
    bool isLight = false;
    float refraction = 0.0f;
    float reflectivity = 0.0f;
    float ior = 1.0f;

    // 纹理指针
    Texture* map_Kd = nullptr;

    Material() : name("default"), Ka(0.2f), Kd(0.8f), Ks(0), Ns(10), d(1) {}
    Material(std::string n, Vec3f c, float ns = 10.0f)
        : name(n), Ka(c * 0.2f), Kd(c), Ks(0.2f), Ns(ns), d(1.0f) {
    }
};

struct Vertex {
    Vec3f pos;
    Vec3f normal;
    Vec2f texcoord; // UV 坐标

    Vertex() : pos(0), normal(0, 1, 0), texcoord(0) {}
    Vertex(Vec3f p, Vec3f n, Vec2f uv = Vec2f(0, 0)) : pos(p), normal(n), texcoord(uv) {}
};

struct Triangle {
    Vertex v0, v1, v2;
    Material mat;
    Vec3f faceNormal;

    Triangle(Vertex _v0, Vertex _v1, Vertex _v2, Material _m)
        : v0(_v0), v1(_v1), v2(_v2), mat(_m) {
        Vec3f e1 = v1.pos - v0.pos;
        Vec3f e2 = v2.pos - v0.pos;
        faceNormal = e1.crossProduct(e2);
        faceNormal.normalize();
    }
};

struct Sphere {
    Vec3f center;
    float radius;
    Material mat;
};

class Model {
private:
    std::vector<Triangle> triangles;
public:
    // 简单的 OBJ 加载器 (支持 v, vn, vt, f)
    bool load(const std::string& filename) {
        std::ifstream file(filename);
        if (!file.is_open()) {
            std::cerr << "无法打开文件: " << filename << std::endl;
            return false;
        }

        std::vector<Vec3f> positions;
        std::vector<Vec3f> normals;
        std::vector<Vec2f> texcoords;
        triangles.clear();

        std::string line;
        while (std::getline(file, line)) {
            std::istringstream iss(line);
            std::string prefix;
            iss >> prefix;

            if (prefix == "v") {
                Vec3f v; iss >> v.x >> v.y >> v.z;
                positions.push_back(v);
            }
            else if (prefix == "vn") {
                Vec3f n; iss >> n.x >> n.y >> n.z;
                normals.push_back(n);
            }
            else if (prefix == "vt") {
                Vec2f t; iss >> t.x >> t.y;
                t.y = 1.0f - t.y; // OBJ通常V轴向上，我们需要根据渲染器调整
                texcoords.push_back(t);
            }
            else if (prefix == "f") {
                std::string vStr;
                int vIdx[3], nIdx[3] = { 0 }, tIdx[3] = { 0 };
                for (int i = 0; i < 3; ++i) {
                    iss >> vStr;
                    size_t p1 = vStr.find('/');
                    size_t p2 = vStr.find('/', p1 + 1);
                    vIdx[i] = std::stoi(vStr.substr(0, p1)) - 1;
                    if (p1 != std::string::npos) {
                        if (p2 != std::string::npos) {
                            // format: v/t/n
                            if (p2 > p1 + 1) tIdx[i] = std::stoi(vStr.substr(p1 + 1, p2 - p1 - 1)) - 1; // has uv
                            nIdx[i] = std::stoi(vStr.substr(p2 + 1)) - 1;
                        }
                        else {
                            // format: v/t
                            tIdx[i] = std::stoi(vStr.substr(p1 + 1)) - 1;
                        }
                    }
                }

                Vertex verts[3];
                for (int i = 0; i < 3; ++i) {
                    verts[i].pos = positions[vIdx[i]];
                    if (normals.size() > 0 && nIdx[i] >= 0) verts[i].normal = normals[nIdx[i]];
                    if (texcoords.size() > 0 && tIdx[i] >= 0) verts[i].texcoord = texcoords[tIdx[i]];
                }

                // 默认白色材质
                triangles.emplace_back(verts[0], verts[1], verts[2], Material());
            }
        }
        return true;
    }

    const std::vector<Triangle>& getTriangles() const {
        return triangles;
    }
};