#pragma once
// Offscreen frame capture for portfolio demo videos.
// Renders into a supersampled FBO, reads each frame back and pipes it to
// ffmpeg, which flips, downsamples (anti-aliasing) and encodes it to H.264.
// Requires ffmpeg on PATH.
#include <cstdio>
#include <vector>

struct OfflineCapture {
    int outW = 0, outH = 0, ss = 2, fps = 60;
    GLuint fbo = 0, colorRb = 0, depthRb = 0;
    FILE* pipe = nullptr;
    std::vector<unsigned char> pixels;

    int w() const { return outW * ss; }
    int h() const { return outH * ss; }

    bool begin(const char* outPath, int width, int height, int supersample, int framerate) {
        outW = width; outH = height; ss = supersample; fps = framerate;

        glGenFramebuffers(1, &fbo);
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        glGenRenderbuffers(1, &colorRb);
        glBindRenderbuffer(GL_RENDERBUFFER, colorRb);
        glRenderbufferStorage(GL_RENDERBUFFER, GL_RGBA8, w(), h());
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, colorRb);
        glGenRenderbuffers(1, &depthRb);
        glBindRenderbuffer(GL_RENDERBUFFER, depthRb);
        glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, w(), h());
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, depthRb);
        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
            fprintf(stderr, "[capture] framebuffer incomplete\n");
            return false;
        }

        pixels.resize((size_t)w() * h() * 3);
        char cmd[1024];
        snprintf(cmd, sizeof(cmd),
            "ffmpeg -y -loglevel error -f rawvideo -pix_fmt rgb24 -s %dx%d -r %d -i - "
            "-vf \"vflip,scale=%d:%d:flags=lanczos,format=yuv420p\" "
            "-c:v libx264 -preset slow -crf 18 -movflags +faststart \"%s\"",
            w(), h(), fps, outW, outH, outPath);
        pipe = _popen(cmd, "wb");
        if (!pipe) {
            fprintf(stderr, "[capture] failed to start ffmpeg\n");
            return false;
        }
        printf("[capture] %dx%d (x%d supersampled) @ %d fps -> %s\n", outW, outH, ss, fps, outPath);
        return true;
    }

    // Bind before drawing a frame.
    void bind() {
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        glViewport(0, 0, w(), h());
    }

    // Call after drawing a frame.
    void write() {
        glBindFramebuffer(GL_READ_FRAMEBUFFER, fbo);
        glPixelStorei(GL_PACK_ALIGNMENT, 1);
        glReadPixels(0, 0, w(), h(), GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
        fwrite(pixels.data(), 1, pixels.size(), pipe);
    }

    int end() {
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        int rc = pipe ? _pclose(pipe) : -1;
        pipe = nullptr;
        printf("[capture] done (ffmpeg exit %d)\n", rc);
        return rc;
    }
};
