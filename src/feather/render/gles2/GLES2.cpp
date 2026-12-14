#include "GLES2.hpp"

#include <GLES2/gl2.h>

#include <cstring>
#include <format>
#include <vector>

#include "../../../debug/Logger.hpp"

#include "../../Feather.hpp"
#include "../../common/Matrix.hpp"

#include "shaders/Shaders.hpp"

static constexpr GLfloat verts[] = {1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f};

static void              loadGlProc(void* procPtr, const char* name) {
    void* proc = reinterpret_cast<void*>(eglGetProcAddress(name));

    if (!proc) {
        Logger::log(LogLevel::ERROR, "eglGetProcAddress(%s) failed", name);
        std::abort();
    }

    *reinterpret_cast<void**>(procPtr) = proc;
}

bool checkGlExt(const char* exts, const char* ext) {
    const size_t extlen = std::strlen(ext);
    const char*  end    = exts + std::strlen(exts);

    while (exts < end) {
        if (*exts == ' ') {
            ++exts;
            continue;
        }

        const size_t n = std::strcspn(exts, " ");

        if (n == extlen && std::strncmp(ext, exts, n) == 0) {
            return true;
        }

        exts += n;
    }

    return false;
}

GLES2::GLES2() {
    if (!g_Feather->m_FEGL->makeCurrent()) {
        Logger::log(LogLevel::ERROR, "Could not make EGL context current!");
        return;
    }

    const char* extsStr = reinterpret_cast<const char*>(glGetString(GL_EXTENSIONS));

    if (extsStr == nullptr) {
        Logger::log(LogLevel::ERROR, "Failed to get GL_EXTENSIONS!");
        return;
    }

    Logger::log(LogLevel::INFO, "Creating GLES2 impl!");

    Logger::log(LogLevel::INFO, "Using     %s", glGetString(GL_VERSION));
    Logger::log(LogLevel::INFO, "Vendor:   %s", glGetString(GL_VENDOR));
    Logger::log(LogLevel::INFO, "Renderer: %s", glGetString(GL_RENDERER));

    m_exts.OES_egl_image          = checkGlExt(extsStr, "GL_OES_EGL_image");
    m_exts.OES_egl_image_external = checkGlExt(extsStr, "GL_OES_EGL_image_external");

    if (m_exts.OES_egl_image) {
        loadGlProc(&m_procs.glEGLImageTargetRenderbufferStorageOES, "glEGLImageTargetRenderbufferStorageOES");
    }

    initPrograms();
}

GLES2::~GLES2() {
    if (m_active) {
        end();
    }

    m_monitorData.clear();
}

void GLES2::initPrograms() {
    quad.create(QUADVERTEXSRC, QUADFRAGSRC);

    quad.color     = quad.getUniformLocation("color");
    quad.posAttrib = quad.getAttribLocation("pos");

    texRgbx.create(TEXVERTSRC, TEXRGBXFRAGSRC);

    texRgbx.proj      = texRgbx.getUniformLocation("proj");
    texRgbx.tex       = texRgbx.getUniformLocation("tex");
    texRgbx.alpha     = texRgbx.getUniformLocation("alpha");
    texRgbx.posAttrib = texRgbx.getAttribLocation("pos");
    texRgbx.texAttrib = texRgbx.getAttribLocation("texcoord");

    texRgba.create(TEXVERTSRC, TEXRGBAFRAGSRC);

    texRgba.proj      = texRgba.getUniformLocation("proj");
    texRgba.tex       = texRgba.getUniformLocation("tex");
    texRgba.alpha     = texRgba.getUniformLocation("alpha");
    texRgba.posAttrib = texRgba.getAttribLocation("pos");
    texRgba.texAttrib = texRgba.getAttribLocation("texcoord");

    if (m_exts.OES_egl_image_external) {
        texExt.create(TEXVERTSRC, TEXEXTFRAGSRC);

        texExt.proj      = texExt.getUniformLocation("proj");
        texExt.tex       = texExt.getUniformLocation("tex");
        texExt.alpha     = texExt.getUniformLocation("alpha");
        texExt.posAttrib = texExt.getAttribLocation("pos");
        texExt.texAttrib = texExt.getAttribLocation("texcoord");
    }
}

GLuint GLES2::compileShader(GLenum type, const char* source) {
    GLuint shader = glCreateShader(type);

    if (!shader) {
        return 0;
    }

    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    GLint compiled = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);

    if (compiled != GL_TRUE) {
        GLint length = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);

        std::vector<char> log(length > 0 ? length : 1);

        glGetShaderInfoLog(shader, length, nullptr, log.data());

        Logger::log(LogLevel::ERROR, "GLES2 impl: Shader compilation failed: %s", log.data());

        glDeleteShader(shader);
        return 0;
    }

    return shader;
}

GLuint GLES2::createProgram(const char* vertexSource, const char* fragmentSource) {
    GLuint vertex   = compileShader(GL_VERTEX_SHADER, vertexSource);
    GLuint fragment = compileShader(GL_FRAGMENT_SHADER, fragmentSource);

    if (!vertex || !fragment) {
        if (vertex) {
            glDeleteShader(vertex);
        }

        if (fragment) {
            glDeleteShader(fragment);
        }

        return 0;
    }

    GLuint program = glCreateProgram();

    glAttachShader(program, vertex);
    glAttachShader(program, fragment);

    glLinkProgram(program);

    GLint linked = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);

    if (linked != GL_TRUE) {
        GLint length = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &length);

        std::vector<char> log(length > 0 ? length : 1);

        glGetProgramInfoLog(program, length, nullptr, log.data());

        Logger::log(LogLevel::ERROR, "GLES2 impl: Program linking failed: %s", log.data());

        glDeleteProgram(program);
        program = 0;
    }

    glDeleteShader(vertex);
    glDeleteShader(fragment);

    return program;
}

void GLES2::viewport(const Vector2D& size) {
    glViewport(0, 0, size.m_x, size.m_y);
}

void GLES2::clear(const Color& color) {
    Logger::log(LogLevel::DEBUG, std::format("GLES2::clear(r: {:.3f}, g: {:.3f}, b: {:.3f}, a: {:.3f})", color.m_r, color.m_g, color.m_b, color.m_a).c_str());

    glClearColor(color.m_r, color.m_g, color.m_b, color.m_a);

    // now clear
    glClear(GL_COLOR_BUFFER_BIT);
}

void GLES2::blend(const bool enabled) {
    if (enabled) {
        glEnable(GL_BLEND);
    } else {
        glDisable(GL_BLEND);
    }
}

void GLES2::blendFunc() {
    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
}

void GLES2::renderTexture(Texture* tex, const Box& box, float alpha) {
    if (!m_active) {
        Logger::log(LogLevel::ERROR, "GLES2::renderTexture() called, but GLES2::begin() failed!");
        return;
    }

    MonitorRenderData& data = m_monitorData[m_currentMonitor];

    if (!tex) {
        return;
    }

    Matrix  glMatrix = data.proj.projectBox(box);
    Shader* shader   = &texRgbx;

    switch (tex->target()) {
        case GL_TEXTURE_2D:
            shader = tex->hasAlpha() ? &texRgba : &texRgbx;
            break;
        case GL_TEXTURE_EXTERNAL_OES:
            if (!m_exts.OES_egl_image_external) {
                return;
            }

            shader = &texExt;
            break;
    }

    blend(true);

    alpha = std::clamp(alpha, 0.0f, 1.0f);

    shader->use();

    glActiveTexture(GL_TEXTURE0);

    tex->bind();

    tex->setParameter(GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    tex->setParameter(GL_TEXTURE_MIN_FILTER, GL_LINEAR);

    glMatrix.transpose();

    shader->setUniform(shader->proj, glMatrix);
    shader->setUniform(shader->tex, 0);
    shader->setUniform(shader->alpha, alpha);

    glVertexAttribPointer(shader->posAttrib, 2, GL_FLOAT, GL_FALSE, 0, verts);
    glVertexAttribPointer(shader->texAttrib, 2, GL_FLOAT, GL_FALSE, 0, verts);

    glEnableVertexAttribArray(shader->posAttrib);
    glEnableVertexAttribArray(shader->texAttrib);

    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

    glDisableVertexAttribArray(shader->posAttrib);
    glDisableVertexAttribArray(shader->texAttrib);

    tex->unbind();
    shader->unuse();
}

bool GLES2::begin(Monitor* monitor) {
    if (m_active) {
        return false;
    }

    MonitorRenderData& data = m_monitorData[monitor];
    Renderbuffer*      rb   = g_Feather->m_FRenderer->m_currentRB;

    data.target             = rb->fb();
    data.proj               = Matrix::matrixProjection(data.target->size());

    data.target->bind();

    blendFunc();

    m_currentMonitor = monitor;
    m_active         = true;

    viewport(data.target->size());

    // render a default monitor background 

    clear(Color(0.09f, 0.09f, 0.09f, 1.0f));

    return true;
}

void GLES2::end() {
    if (!m_active || !m_currentMonitor) {
        return;
    }

    glFlush();

    m_currentMonitor = nullptr;
    m_active         = false;
}