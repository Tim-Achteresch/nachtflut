// Laedt Texturen (ueber Windows Imaging) und die mit tools/ erzeugten Modelle.
#pragma once
#include "gl.h"
#include "mesh.h"
#include <functional>
#include <string>
#include <vector>

struct TexVertex { vec3 p, n; float u, v; };
struct CharVertex { vec3 p, n; float u, v; uint8_t bone[4]; uint8_t weight[4]; };
struct GpuMesh { GLuint vao = 0; GLsizei count = 0; };
struct Material { GLuint diff = 0, nor = 0, arm = 0; float metal = 0, rough = 1; bool alpha = false; std::string name; };
struct ModelPart { GpuMesh mesh; Material mat; };
struct Model { std::vector<ModelPart> parts; vec3 lo{1e9f, 1e9f, 1e9f}, hi{-1e9f, -1e9f, -1e9f}; float radius = 0; };

std::string assetPath(const std::string& rel);                        // assets/ neben der EXE oder im Projektordner
bool decodeImage(const std::string& file, int& w, int& h, std::vector<uint8_t>& rgba, int forceSize = 0);
extern std::function<void(bool)> onTexture; // nach jeder Textur; wahr, wenn sie erst gepackt werden musste
void prefetchImages(); // alle Bilder im Hintergrund dekodieren
void setTextureDetail(int skipMips); // vor dem Laden: 0 volle Schaerfe, 1 halbe
GLuint loadTexture(const std::string& file, bool srgb);               // mit Mipmaps, wird zwischengespeichert
GLuint loadTextureArray(const std::vector<std::string>& files, bool srgb, int size);
Model loadModel(const std::string& name);
GpuMesh uploadTexMesh(const std::vector<TexVertex>& v, const std::vector<uint32_t>& i);
GpuMesh uploadCharMesh(const std::vector<CharVertex>& v, const std::vector<uint32_t>& i);

struct Reader { // kleiner, bereichsgepruefter Binaerleser
    std::vector<uint8_t> d; size_t o = 0;
    explicit Reader(const std::string& file);
    void raw(void* p, size_t n);
    uint32_t u32() { uint32_t v; raw(&v, 4); return v; }
    float f32() { float v; raw(&v, 4); return v; }
    std::string str();
    template <class T> std::vector<T> arr(size_t n) { std::vector<T> v(n); raw(v.data(), n * sizeof(T)); return v; }
};
