#pragma once

// todo: split this into .frag, .vert files in shaders/ and convert them at compile time, or a runtime loader

inline constexpr char QUADVERTEXSRC[]  = R"(
    #version 100

    attribute vec2 pos;

    void main() {
        gl_Position = vec4(pos, 0.0, 1.0);
    }
)";

inline constexpr char QUADFRAGSRC[]    = R"(
    #version 100

    precision mediump float;
    uniform   vec4    color;

    void main() {
        gl_FragColor = color;
    }
)";

inline constexpr char TEXVERTSRC[]     = R"(
    #version 100

    uniform   mat3 proj;
    attribute vec2 pos;

    attribute vec2 texcoord;
    varying   vec2 v_texcoord;

    void main() {
        gl_Position = vec4(proj * vec3(pos, 1.0), 1.0);
        v_texcoord  = texcoord;
    }
)";

inline constexpr char TEXRGBXFRAGSRC[] = R"(
    #version 100

    #ifdef GL_FRAGMENT_PRECISION_HIGH
    precision highp   float;
    #else
    precision mediump float;
    #endif

    varying vec2      v_texcoord;
    uniform sampler2D tex;
    uniform float     alpha;

    void main() {
        gl_FragColor = vec4(texture2D(tex, v_texcoord).rgb, 1.0) * alpha;
    }
)";

inline constexpr char TEXRGBAFRAGSRC[] = R"(
    #version 100

    #ifdef GL_FRAGMENT_PRECISION_HIGH
    precision highp float;
    #else
    precision mediump float;
    #endif

    varying vec2      v_texcoord;
    uniform sampler2D tex;
    uniform float     alpha;

    void main() {
        gl_FragColor = texture2D(tex, v_texcoord) * alpha;
    }
)";

inline constexpr char TEXEXTFRAGSRC[]  = R"(
    #version 100

    #extension GL_OES_EGL_image_external : require

    #ifdef GL_FRAGMENT_PRECISION_HIGH
    precision highp float;
    #else
    precision mediump float;
    #endif

    varying vec2               v_texcoord;
    uniform samplerExternalOES tex;
    uniform float              alpha;

    void main() {
        gl_FragColor = texture2D(tex, v_texcoord) * alpha;
    }
)";