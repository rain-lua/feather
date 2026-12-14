
#pragma once

#include <GLES2/gl2.h>
#include <GLES2/gl2ext.h>

#include "resources/Framebuffer.hpp"
#include "resources/Shader.hpp"

#include "../../classes/Monitor.hpp"
#include "../../common/Box.hpp"
#include "../../common/Color.hpp"
#include "../../common/Matrix.hpp"

#include <unordered_map>

struct MonitorRenderData {
    Framebuffer* target; // rb->fb();
    Matrix       proj;
};

class GLES2 {
  public:
    GLES2();
    ~GLES2();

    bool begin(Monitor* monitor);

    void viewport(const Vector2D& size);
    void clear(const Color& color);
    void blend(const bool enabled);
    void blendFunc();
    void renderTexture(Texture* tex, const Box& box, float alpha);

    void end();

    bool active() {
        return m_active;
    }

    struct {
        bool OES_egl_image          = false;
        bool OES_egl_image_external = false;
    } m_exts;

    struct {
        PFNGLEGLIMAGETARGETRENDERBUFFERSTORAGEOESPROC glEGLImageTargetRenderbufferStorageOES;
    } m_procs;

  private:
    GLuint                                          createProgram(const char* vertexSource, const char* fragmentSource);
    GLuint                                          compileShader(GLenum type, const char* source);

    void                                            initPrograms();

    std::unordered_map<Monitor*, MonitorRenderData> m_monitorData;

    Shader                                          quad;

    Shader                                          texRgbx;
    Shader                                          texRgba;
    Shader                                          texExt;

    bool                                            m_active         = false;
    Monitor*                                        m_currentMonitor = nullptr;

    friend class Shader;
};