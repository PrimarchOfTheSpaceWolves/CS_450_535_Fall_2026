#include <iostream>
#include <string>
#define PRO_USE_GLFW
#include "pro/Prometheus.hpp"
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
using namespace std;

struct ForgeVertex {
    glm::vec3 pos = glm::vec3(0,0,0);
    glm::vec4 color = glm::vec4(1,1,1,1);
    glm::vec3 normal = glm::vec3(0,0,0);

    ForgeVertex() {};
    ForgeVertex(glm::vec3 p) { pos = p; };
    ForgeVertex(glm::vec3 p, glm::vec4 c, glm::vec3 n) {
        pos = p;
        color = c;
        normal = n;
    };
};

struct UniformPush {
    alignas(16) glm::mat4 modelMat;
};

struct UBOVertex {
    alignas(16) glm::mat4 viewMat;
    alignas(16) glm::mat4 projMat;
};

struct alignas(16) UBOFragment {
    glm::vec4 cameraPos;
    alignas(16) uint32_t lightCnt;
};

struct alignas(16) PointLight {
    glm::vec4 pos;
    glm::vec4 color;
};

bool didWindowResize = false;
glm::mat4 modelMat(1.0);
string tString = "v";
UBOVertex uboVertHost {};
UBOFragment uboFragHost {};
vector<PointLight> hostLights {};

glm::vec3 camEye = {-1.0f, 1.0f, 1.0f};
glm::vec3 camCenter = {0.0f, 0.0f, 0.0f};
glm::vec3 camUp = {0.0f, 1.0f, 0.0f};

static void window_resize_callback( GLFWwindow *window, 
                                    int width, int height) {
    didWindowResize = true;
}

void printRM(string name, glm::mat2 &M) {
    cout << name << ":" << endl;
    for(int i = 0; i < 2; i++) {
        for(int j = 0; j < 2; j++) {
            cout << M[j][i] << ", ";
        }
        cout << endl;
    }
}

void printRM(string name, glm::mat3 &M) {
    cout << name << ":" << endl;
    for(int i = 0; i < 3; i++) {
        for(int j = 0; j < 3; j++) {
            cout << M[j][i] << ", ";
        }
        cout << endl;
    }
}

void printRM(string name, glm::mat4 &M) {
    cout << name << ":" << endl;
    for(int i = 0; i < 4; i++) {
        for(int j = 0; j < 4; j++) {
            cout << M[j][i] << ", ";
        }
        cout << endl;
    }
}

static void key_callback(GLFWwindow *window, int key, int scancode,
                        int action, int mods) {
    float angle = 5.0f;
    float speed = 0.1f;
    if(action == GLFW_PRESS || action == GLFW_REPEAT) {
        switch(key) {
            case GLFW_KEY_ESCAPE:
                glfwSetWindowShouldClose(window, true);
                break;
            case GLFW_KEY_SPACE:
                modelMat = glm::mat4(1.0f);
                tString = "v";
                break;
            case GLFW_KEY_Q:
                modelMat = glm::rotate(glm::radians(angle),
                                        glm::vec3(0,0,1))*modelMat;
                tString = "R(+" + to_string(angle) + ")*" + tString;
                break;
            case GLFW_KEY_E:
                modelMat = glm::rotate(glm::radians(-angle),
                                        glm::vec3(0,0,1))*modelMat;
                tString = "R(-" + to_string(angle) + ")*" + tString;
                break;
            case GLFW_KEY_F:
                modelMat = glm::scale(glm::vec3(0.8,1,1))*modelMat;
                tString = "Sx(0.8)*" + tString;
                break;
            case GLFW_KEY_G:
                modelMat = glm::scale(glm::vec3(1.25,1,1))*modelMat;
                tString = "Sx(1.25)*" + tString;
                break;
            case GLFW_KEY_R:
                modelMat = glm::scale(glm::vec3(1,0.8,1))*modelMat;
                tString = "Sy(0.8)*" + tString;
                break;
            case GLFW_KEY_T:
                modelMat = glm::scale(glm::vec3(1,1.25,1))*modelMat;
                tString = "Sy(1.25)*" + tString;
                break;
            case GLFW_KEY_W:
                modelMat = glm::translate(glm::vec3(0,0.1,0))*modelMat;
                tString = "Ty(0.1)*" + tString;
                break;
            case GLFW_KEY_S:
                modelMat = glm::translate(glm::vec3(0,-0.1,0))*modelMat;
                tString = "Ty(-0.1)*" + tString;
                break;
            case GLFW_KEY_D:
                modelMat = glm::translate(glm::vec3(0.1,0,0))*modelMat;
                tString = "Tx(0.1)*" + tString;
                break;
            case GLFW_KEY_A:
                modelMat = glm::translate(glm::vec3(-0.1,0,0))*modelMat;
                tString = "Tx(-0.1)*" + tString;
                break;
            case GLFW_KEY_Z:
                modelMat = glm::rotate(glm::radians(angle),
                                        glm::vec3(0,1,0))*modelMat;
                tString = "Ry(+" + to_string(angle) + ")*" + tString;
                break;
            case GLFW_KEY_C:
                modelMat = glm::rotate(glm::radians(-angle),
                                        glm::vec3(0,1,0))*modelMat;
                tString = "Ry(-" + to_string(angle) + ")*" + tString;
                break;
            case GLFW_KEY_K:
                camEye.z += speed;
                camCenter.z += speed;
                break;
            case GLFW_KEY_I:
                camEye.z -= speed;
                camCenter.z -= speed;
                break;
            default:
                break;
        }

        printRM("Model:", modelMat);
        cout << "Transform: " << tString << endl;
    }
}

pro::HostMesh<ForgeVertex> makeQuad(glm::vec2 dim, 
                                    glm::vec3 center,
                                    glm::vec4 color) {
    pro::HostMesh<ForgeVertex> firstMesh {};
    glm::vec2 d1 = dim/2.0f;
    glm::vec3 n = glm::vec3(0,0,-1);
    
    firstMesh.vertices = {
        {{-d1.x + center.x, -d1.y + center.y,   center.z}, color, n},
        {{d1.x + center.x,  -d1.y + center.y,   center.z}, color, n},
        {{d1.x + center.x,  d1.y + center.y,    center.z}, color, n},
        {{-d1.x + center.x, d1.y + center.y,    center.z}, color, n}
    };
    firstMesh.indices = {
        0,2,3,
        2,0,1
    };

    return firstMesh;
}

void computeOneNormal(
    pro::HostMesh<ForgeVertex> &m,
    int i1, int i2, int i3
) {
    glm::vec3 p1 = m.vertices[i1].pos;
    glm::vec3 p2 = m.vertices[i2].pos;
    glm::vec3 p3 = m.vertices[i3].pos;

    glm::vec3 s1 = p2 - p1;
    glm::vec3 s2 = p3 - p1;

    glm::vec3 N = glm::normalize(glm::cross(s1,s2));

    m.vertices[i1].normal += N;
    m.vertices[i2].normal += N;
    m.vertices[i3].normal += N;
}

void computeAllNormals(pro::HostMesh<ForgeVertex> &m) {
    for(int i = 0; i < m.indices.size(); i+=3) {
        computeOneNormal(m, m.indices[i], m.indices[i+1], m.indices[i+2]);
    }

    for(int i = 0; i < m.vertices.size(); i++) {
        m.vertices[i].normal = glm::normalize(m.vertices[i].normal);
    }
}

pro::HostMesh<ForgeVertex> makeCylinder(
    float length, float radius, int faceCnt
) {
    pro::HostMesh<ForgeVertex> mesh {};

    float angleInc = glm::radians(360.0 / faceCnt);
    float hl = length/2.0f;
    glm::vec4 red = glm::vec4(1,0,0,1);
    glm::vec4 green = glm::vec4(0,1,0,1);
    int maxV = 2*faceCnt;

    for(int i = 0; i < faceCnt; i++) {
        float angle = i*angleInc;
        glm::vec3 p1 = {-hl, radius*sin(angle), radius*cos(angle)};
        glm::vec3 p2 = {+hl, radius*sin(angle), radius*cos(angle)};
        mesh.vertices.push_back({p1, red, {0,0,0}});
        mesh.vertices.push_back({p2, green, {0,0,0}});

        int bi = i*2;
        mesh.indices.push_back(bi);
        mesh.indices.push_back(bi+1);
        mesh.indices.push_back((bi+2)%maxV);

        mesh.indices.push_back(bi+1);
        mesh.indices.push_back((bi+3)%maxV);
        mesh.indices.push_back((bi+2)%maxV);
    }

    computeAllNormals(mesh);

    return mesh;
}

int main(int argc, char **argv) {

    /*
    cout << argc << " ARGUMENTS" << endl;
    for(int i = 0; i < argc; i++) {
        cout << i << ": " << argv[i] << endl;
    }

    Assimp::Importer importer;
    const aiScene* scene = importer.ReadFile(
        "sampleData/models/bunnyteatime.glb",
        aiProcess_Triangulate | aiProcess_FlipUVs |
        aiProcess_GenNormals | aiProcess_JoinIdenticalVertices
    );

    if(!scene || 
        scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE ||
        !scene->mRootNode
    ) {
        cerr << "ERROR: " << importer.GetErrorString() << endl;
        exit(1);
    }

    for(unsigned int i = 0; i < scene->mNumMeshes; i++) {
        cout << "MESH " << i << ":" << endl;
        cout << "Num verts: " << scene->mMeshes[i]->mNumVertices << endl;
    }

    cout << "BEGIN GLM EXERCISE" << endl;
    glm::vec3 a = {1,4,0};
    glm::vec3 b = {2,3,2};
    cout << "a.x/r: " << a.x << " " << a.r << endl;
    cout << "a: " << glm::to_string(a) << endl;
    cout << "b: " << glm::to_string(b) << endl;
    glm::vec3 c = b - a;
    cout << "c: " << glm::to_string(c) << endl;

    float alen = glm::length(a);
    cout << "Length a: " << alen << endl;

    a = 5.0f*a;
    alen = glm::length(a);
    cout << "New a: " << glm::to_string(a) << endl;
    cout << "New length a: " << alen << endl;
    
    glm::vec3 normA = glm::normalize(a);
    float anormlen = glm::length(normA);
    cout << "normA: " << glm::to_string(normA) << endl;
    cout << "normA len: " << anormlen << endl;

    glm::vec3 normB = glm::normalize(b);
    float dotAB = glm::dot(normA, normB);
    float degAB = glm::degrees(glm::acos(dotAB));
    cout << "dotAB: " << dotAB << endl;
    cout << "degAB: " << degAB << endl;

    glm::vec3 d = {0,0,1};
    float dotAD = glm::dot(normA, d);
    float degAD = glm::degrees(glm::acos(dotAD));
    cout << "dotAD: " << dotAD << endl;
    cout << "degAD: " << degAD << endl;

    glm::vec3 e = {7,8,0};
    cout << "a: " << glm::to_string(a) << endl;
    cout << "e: " << glm::to_string(e) << endl;
    glm::vec3 crossAE = glm::cross(a,e);
    glm::vec3 crossEA = glm::cross(e,a);
    cout << "A x E = " << glm::to_string(crossAE) << endl;
    cout << "E x A = " << glm::to_string(crossEA) << endl;

    glm::vec3 D = {0,1,-1};
    D = glm::normalize(D);
    glm::vec3 W = -D;
    glm::vec3 T = {0,1,0};
    glm::vec3 U = glm::normalize(glm::cross(T,W));
    glm::vec3 V = glm::normalize(glm::cross(W,U));
    cout << "U = " << glm::to_string(U) << endl;
    cout << "V = " << glm::to_string(V) << endl;
    cout << "W = " << glm::to_string(W) << endl;
    cout << glm::dot(U,V) << " "
         << glm::dot(U,W) << " "
         << glm::dot(V,W) << endl;

    glm::vec3 P = {2,0,-3};
    float u = glm::dot(P,U);
    float v = glm::dot(P,V);
    float w = glm::dot(P,W);
    cout << u << "," << v << "," << w << endl;
    */

    glm::mat3 M = glm::mat3(1,2,3,4,5,6,7,8,9);
    printRM("M", M);
    glm::mat3 I = glm::mat3(1.0);
    glm::mat3 Z = glm::mat3(0.0);
    glm::mat3 F = glm::mat3(5.0);
    printRM("I", I);
    printRM("Z", Z);
    printRM("F", F);
    glm::vec3 U = glm::normalize(glm::vec3(1,1,0));
    glm::vec3 V = glm::normalize(glm::vec3(-1,1,0));
    glm::vec3 W = glm::normalize(glm::cross(U,V));
    glm::mat3 B = glm::mat3(U,V,W);
    printRM("B", B);

    glm::mat3 Mt = glm::transpose(M);
    printRM("Mt", Mt);

    glm::mat3 A = glm::mat3(1,0,0,0,2,0,0,0,1);
    glm::mat3 C = glm::mat3(0.5,0,0,0,1,0,0,0,1);
    printRM("A", A);
    printRM("C", C);
    glm::mat3 T = C*A;
    printRM("T", T);
    glm::vec3 p = glm::vec3(2,4,8);
    glm::vec3 np = T*p;
    cout << "p: " << glm::to_string(p) << endl;
    cout << "np: " << glm::to_string(np) << endl;

    glm::vec2 g = glm::vec2(5,1);
    glm::vec2 h = glm::vec2(-2,6);
    glm::mat2 K = glm::mat2(g,h);
    printRM("K", K);
    float areaT = glm::determinant(K)/2.0f;
    cout << "Area triangle: " << areaT << endl;
    K = glm::mat2(h,g);
    areaT = glm::determinant(K)/2.0f;
    cout << "Area triangle now: " << areaT << endl;

    glm::mat3 Q = glm::mat3(3,2,1,
                            1,3,2,
                            1,2,3);

    glm::mat3 Qi = glm::inverse(Q);

    printRM("Q", Q);
    printRM("Qi", Qi);
    glm::mat3 maybeI = Q*Qi;
    printRM("Maybe I?", maybeI);
    
    cout << "BEGIN VULKAN EXERCISE" << endl;

    if(!glfwInit()) {
        cerr << "Error: GLFW did not init!" << endl;
        exit(1);
    }

    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    glfwWindowHint(GLFW_RESIZABLE, true);

    string appName = "ProfExercise12";
    string windowTitle = appName + ": realemj";
    GLFWwindow *window = glfwCreateWindow(800, 600, windowTitle.c_str(),
                                            nullptr, nullptr);

    if(!window) {
        cerr << "Error: Could not create window!" << endl;
        glfwTerminate();
        exit(1);
    }

    glfwSetFramebufferSizeCallback(window, window_resize_callback);
    glfwSetKeyCallback(window, key_callback);

    {
        pro::VulkanCoreCreateInfo coreCreateInfo {};
        coreCreateInfo.appName = appName;

        pro::prepareVulkanInitGLFWFunctions(coreCreateInfo, window);

        pro::VulkanCore vkCore(coreCreateInfo);

        pro::CommandData frameCmd = pro::createFrameCommandData(vkCore);

        pro::VulkanPipelineCreateInfo pipelineCreateInfo(vkCore);

        pipelineCreateInfo.shaderInfo = {
            pro::VulkanShaderCreateInfo(
                "build/compiledshaders/" + appName + "/shader.vert.spv",
                vk::ShaderStageFlagBits::eVertex
            ),
            pro::VulkanShaderCreateInfo(
                "build/compiledshaders/" + appName + "/shader.frag.spv",
                vk::ShaderStageFlagBits::eFragment
            )
        };

        pipelineCreateInfo.bindDesc = vk::VertexInputBindingDescription(
            0, sizeof(ForgeVertex), vk::VertexInputRate::eVertex
        );

        pipelineCreateInfo.attribDesc = {
            vk::VertexInputAttributeDescription(
                0, // location
                0, // binding
                vk::Format::eR32G32B32Sfloat, // (x,y,z)
                offsetof(ForgeVertex, pos)
            ),
            vk::VertexInputAttributeDescription(
                1, // location
                0, // binding
                vk::Format::eR32G32B32A32Sfloat, // (r,g,b,a)
                offsetof(ForgeVertex, color)
            ),
            vk::VertexInputAttributeDescription(
                2, // location
                0, // binding
                vk::Format::eR32G32B32Sfloat, // (x,y,z)
                offsetof(ForgeVertex, normal)
            )
        };

        pipelineCreateInfo.pushConstantRanges = {
            {vk::ShaderStageFlagBits::eVertex, 0, sizeof(UniformPush)}
        };

        pro::DescriptorSetLayoutPack layoutPack = 
            pro::DescriptorSetLayoutPack(
                vkCore.device(),
                {
                    {
                        vk::DescriptorSetLayoutBinding(
                            0, vk::DescriptorType::eUniformBuffer,
                            1, vk::ShaderStageFlagBits::eVertex
                        ),
                        vk::DescriptorSetLayoutBinding(
                            1, vk::DescriptorType::eUniformBuffer,
                            1, vk::ShaderStageFlagBits::eFragment
                        ),
                        vk::DescriptorSetLayoutBinding(
                            2, vk::DescriptorType::eStorageBuffer,
                            1, vk::ShaderStageFlagBits::eFragment
                        )
                    }
                }
            );

        pipelineCreateInfo.allDescSetLayouts
        = pro::extractLayoutsOnly(layoutPack.data());

        pipelineCreateInfo.rasterizerInfo.cullMode = vk::CullModeFlagBits::eNone;
        pipelineCreateInfo.depthStencilInfo.depthCompareOp
        = vk::CompareOp::eGreater;

        pro::VulkanPipelineData pipelineData
         = pro::createVulkanPipeline(vkCore.device(), pipelineCreateInfo);

        vector<pro::HostMesh<ForgeVertex>> allHostMeshes {};
        /*
        pro::HostMesh<ForgeVertex> hostMesh {};
        hostMesh.vertices = {
            {{-0.5f, -0.5f, 0.5f}},
            {{0.5f, -0.5f, 0.5f}},
            {{0.5f, 0.5f, 0.5f}},
            {{-0.5f, 0.5f, 0.5f}}
        };
        hostMesh.indices = {
            0,2,3,
            2,0,1
        };
        allHostMeshes.push_back(hostMesh);
        */

        /*
        pro::HostMesh<ForgeVertex> firstMesh = makeQuad(
            glm::vec2(1.0f, 1.0f),
            glm::vec3(0.0f, 0.0f, 0.5f),
            glm::vec4(1.0f, 0.0f, 0.0f, 1.0f)
        );
        allHostMeshes.push_back(firstMesh);

        float offsetZ = 0.0001f; // 0.2f;
        pro::HostMesh<ForgeVertex> secondMesh = makeQuad(
            glm::vec2(1.0f, 0.8f),
            glm::vec3(0.2f, 0.0f, 0.5f+offsetZ),
            glm::vec4(0.0f, 1.0f, 0.0f, 1.0f)
        );
        allHostMeshes.push_back(secondMesh);
        */

        auto cylinder = makeCylinder(1.0f, 0.5f, 10);
        allHostMeshes.push_back(cylinder);

        vector<pro::VulkanMesh> allMeshes {};
        allMeshes.resize(allHostMeshes.size());

        // Host-visible version
        for(int i = 0; i < allHostMeshes.size(); i++) {
            allMeshes[i] = pro::createVulkanMesh(
                vkCore.allocator(),
                allHostMeshes[i],
                false
            );
            pro::copyToHostVisibleVulkanMesh(
                vkCore.allocator(),
                allMeshes[i],
                allHostMeshes[i]
            );
        }

        uint32_t framesRendered = 0;
        int numberFramesInFlight = 1;

        vk::QueryPoolCreateInfo qi {};
        qi.queryType = vk::QueryType::eTimestamp;
        qi.queryCount = 2;
        auto qPool = vk::raii::QueryPool(vkCore.device(), qi);

        hostLights.push_back({{0.0f, 0.5f, +0.5f, 1.0f},{1,1,1,1}});
        hostLights.push_back({{0.0f, 0.5f, -0.5f, 1.0f},{1,1,1,1}});

        auto ssboLights = pro::createVulkanBuffer(
            vkCore.allocator(),
            sizeof(PointLight)*hostLights.size(),
            vk::BufferUsageFlagBits::eStorageBuffer,
            pro::createVMAHostVisibleInfo()
        );

        pro::copyToHostVisibleVulkanBuffer(
            vkCore.allocator(),
            ssboLights, 
            hostLights.data());

        auto uboVertData = pro::createVulkanBuffer(
            vkCore.allocator(), 
            sizeof(UBOVertex),
            vk::BufferUsageFlagBits::eUniformBuffer,
            pro::createVMAHostVisibleInfo());

        auto uboFragData = pro::createVulkanBuffer(
            vkCore.allocator(), 
            sizeof(UBOFragment),
            vk::BufferUsageFlagBits::eUniformBuffer,
            pro::createVMAHostVisibleInfo());

        pro::DescriptorSetPack descSetPack
         = { vkCore.device(), layoutPack.data() };

        descSetPack.updateBuffer(
            vkCore.device(),
            0,      // set
            0,      // binding
            uboVertData,
            vk::DescriptorType::eUniformBuffer
        ); 

        descSetPack.updateBuffer(
            vkCore.device(),
            0,      // set
            1,      // binding
            uboFragData,
            vk::DescriptorType::eUniformBuffer
        ); 

        descSetPack.updateBuffer(
            vkCore.device(),
            0,      // set
            2,      // binding
            ssboLights,
            vk::DescriptorType::eStorageBuffer
        ); 

        while(!glfwWindowShouldClose(window)) {
            glfwPollEvents();

            if(didWindowResize) {
                cout << "Resized!" << endl;
                vkCore.doWindowResize();
                didWindowResize = false;
            }

            uint32_t flightIndex = framesRendered % numberFramesInFlight;
            uint32_t swapIndex = pro::acquireNextSwapImage(vkCore, frameCmd);
            frameCmd.beginRecording();
            frameCmd.buffer().resetQueryPool(qPool, 0, 2);
            frameCmd.buffer().writeTimestamp2(
                vk::PipelineStageFlagBits2::eTopOfPipe, qPool, 0);

            pro::performImageTransition(
                frameCmd.buffer(),
                vkCore.swapchain().swaps[swapIndex].image,
                pro::IMAGE_STATE_TYPE::UNDEF,
                pro::IMAGE_STATE_TYPE::COLOR
            );

            auto colorAtt = pro::createColorAttachment(
                vkCore.swapchain().swaps[swapIndex].view,
                {1.0f, 1.0f, 0.0f, 1.0f}
            );

            auto depthAtt = pro::createDepthAttachment(
                vkCore.depthImages()[swapIndex].view,
                vk::ClearDepthStencilValue{0.0f, 0}
            );

            vk::RenderingInfoKHR ri {};
            ri.setRenderArea(vk::Rect2D({0,0}, vkCore.swapchain().extent));
            ri.setLayerCount(1);
            ri.setColorAttachments(colorAtt);
            ri.setPDepthAttachment(&depthAtt);
            frameCmd.buffer().beginRendering(ri);
            frameCmd.buffer().bindPipeline(
                vk::PipelineBindPoint::eGraphics,
                pipelineData.pipeline
            );

            vk::Viewport vps[] = { pro::makeDefaultViewport(vkCore) };
            frameCmd.buffer().setViewport(0, vps);

            vk::Rect2D scs[] = { pro::makeDefaultScissors(vkCore) };
            frameCmd.buffer().setScissor(0, scs);

            UniformPush pv = {};
            pv.modelMat = modelMat;
            frameCmd.buffer().pushConstants(
                pipelineData.layout,
                vk::ShaderStageFlagBits::eVertex,
                0, sizeof(UniformPush),
                &pv
            );

            uboVertHost.viewMat = glm::lookAt(camEye, camCenter, camUp);
            float fov = glm::radians(90.0f);
            float w = ((float)vkCore.swapchain().extent.width);
            float h = ((float)vkCore.swapchain().extent.height);
            float aspectRatio = w/h;
            float near = 0.01f;
            float far = 20.0f;
            //uboVertHost.projMat = glm::perspective(fov, aspectRatio, near, far);  
            uboVertHost.projMat = glm::infinitePerspective(fov, aspectRatio, near);
            uboVertHost.projMat[2][2] = 0.0f;
            uboVertHost.projMat[3][2] = near;

            pro::copyToHostVisibleVulkanBuffer(
                vkCore.allocator(),
                uboVertData, &uboVertHost);

            uboFragHost.cameraPos = glm::vec4(camEye, 1.0f);
            uboFragHost.lightCnt = hostLights.size();
            pro::copyToHostVisibleVulkanBuffer(
                vkCore.allocator(),
                uboFragData, &uboFragHost
            );

            frameCmd.buffer().bindDescriptorSets(
                vk::PipelineBindPoint::eGraphics,
                *pipelineData.layout,
                0, descSetPack.sets(), nullptr
            );

            for(int i = 0; i < allMeshes.size(); i++) {
                pro::recordDrawVulkanMesh(frameCmd.buffer(), allMeshes[i]);
            }

            frameCmd.buffer().endRendering();

            pro::performImageTransition(
                frameCmd.buffer(),
                vkCore.swapchain().swaps[swapIndex].image,
                pro::IMAGE_STATE_TYPE::COLOR,
                pro::IMAGE_STATE_TYPE::PRESENT
            );

            frameCmd.buffer().writeTimestamp2(
                vk::PipelineStageFlagBits2::eBottomOfPipe, qPool, 1);

            frameCmd.endRecording();
            pro::submitForFrame(vkCore, frameCmd, swapIndex);

            if(!pro::presentSwapImage(vkCore, swapIndex)) {
                cerr << "Warning: Present failed." << endl;
            }

            framesRendered++;

            auto poolResult = qPool.getResults<uint64_t>(
                0, 2, 2*sizeof(uint64_t), sizeof(uint64_t),
                vk::QueryResultFlagBits::e64 | vk::QueryResultFlagBits::eWait
            );
            vector<uint64_t> results = poolResult.value;
            auto props = vkCore.physicalDevice().getProperties();
            double nsPerTick = props.limits.timestampPeriod;
            double timePassed = (results[1] - results[0])*nsPerTick;
            //cout << "TIME PASSED: " << timePassed << endl;
        }
        
        vkCore.device().waitIdle();
    } // Cleanup starts here

    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}
