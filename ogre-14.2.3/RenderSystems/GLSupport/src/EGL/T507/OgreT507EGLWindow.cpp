/*
-----------------------------------------------------------------------------
This source file is part of OGRE
    (Object-oriented Graphics Rendering Engine)
For the latest info, see http://www.ogre3d.org/

Copyright (c) 2000-2014 Torus Knot Software Ltd

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.
-----------------------------------------------------------------------------
*/

#include "OgreException.h"
#include "OgreLogManager.h"
#include "OgreRoot.h"
#include "OgreStringConverter.h"

#include "OgreGLRenderSystemCommon.h"

#include "OgreT507EGLSupport.h"
#include "OgreT507EGLWindow.h"
#include "OgreViewport.h"
// #include "fbinfo.h"

#include <algorithm>
#include <climits>
#include <fcntl.h>
#include <iostream>
#include <linux/fb.h>
#include <sys/ioctl.h>
#include <unistd.h>

struct shadow_fbdev_window
{
    unsigned short width;
    unsigned short height;
};

static int fb_info(const char* filename, int* width, int* height)
{
    int fd = -1;
    struct fb_var_screeninfo vinfo;

    memset(&vinfo, 0, sizeof(vinfo));
    fd = open(filename, O_RDWR);
    if (fd < 0)
    {
        printf("open: %s failed\n", filename);
        return -1;
    }

    if (ioctl(fd, FBIOGET_VSCREENINFO, &vinfo) < 0)
    {
        printf("fbioget err\n");
        return -2;
    }

    *width = vinfo.xres;
    *height = vinfo.yres;

    close(fd);
    return 0;
}

static EGLNativeWindowType createNativeWindow(unsigned short width, unsigned short height)
{
    struct shadow_fbdev_window* fbwin = (struct shadow_fbdev_window*)malloc(sizeof(struct shadow_fbdev_window));
    if (fbwin == NULL)
    {
        return 0;
    }
    fbwin->width = width;
    fbwin->height = height;
    return (EGLNativeWindowType)fbwin;
}

namespace Ogre
{
T507EGLWindow::T507EGLWindow(T507EGLSupport* glsupport) : EGLWindow(glsupport)
{
    mContext = nullptr;
    mEglDisplay = EGL_NO_DISPLAY;
    mEglSurface = EGL_NO_SURFACE;
    mEglConfig = nullptr;
    mIsExternal = false;
}

void T507EGLWindow::destroy()
{
    if (mClosed)
        return;

    mClosed = true;
    mActive = false;
    printf("*****************************T507EGLWindow %d***********************************\n", __LINE__);

    if (mContext)
    {
        printf("*****************************T507EGLWindow %d***********************************\n", __LINE__);
        eglMakeCurrent(mEglDisplay, EGL_NO_SURFACE, EGL_NO_SURFACE, mContext);
        eglDestroyContext(mEglDisplay, mContext);
        eglDestroySurface(mEglDisplay, mEglSurface);
        eglTerminate(mEglDisplay);

        free((void*)mContext);
        delete mContext;
        mContext = nullptr;
    }
    printf("*****************************T507EGLWindow %d***********************************\n", __LINE__);
}

void T507EGLWindow::swapBuffers()
{
    // printf("T507EGLWindow::swapBuffers\n");
    mContext->setCurrent();
    if (eglSwapBuffers(mEglDisplay, mEglSurface) == EGL_FALSE)
    {
        EGL_CHECK_ERROR
        OGRE_EXCEPT(Exception::ERR_RENDERINGAPI_ERROR, "Fail to SwapBuffers");
    }
}

void T507EGLWindow::create(const String& name, uint width, uint height, bool fullScreen,
                           const NameValuePairList* miscParams)
{
    printf("*****************************T507EGLWindow %d***********************************\n", __LINE__);
    mName = name;
    int cache_width = 0;
    int cache_height = 0;
    egl_devices_fb_context_t* ctx = &fb_context;

    ctx->eglNativeDisplayType = (EGLNativeDisplayType)0;
    ctx->egldisplay = eglGetDisplay(ctx->eglNativeDisplayType);
    eglInitialize(ctx->egldisplay, NULL, NULL);
    mIsExternalGLControl = false;
    mEglDisplay = ctx->egldisplay;
    assert(eglGetError() == EGL_SUCCESS);
    eglBindAPI(EGL_OPENGL_ES_API);

    EGLint s_configAttribs[] = {EGL_SURFACE_TYPE, EGL_WINDOW_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT, EGL_RED_SIZE,
                                8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8,
                                // EGL_STENCIL_SIZE,
                                // 8,
                                EGL_NONE};

    eglChooseConfig(ctx->egldisplay, s_configAttribs, &(ctx->eglconfig), 1, &(ctx->numconfigs));

    mEglConfig = ctx->eglconfig;
    assert(eglGetError() == EGL_SUCCESS);
    // assert(ctx->numconfigs == 1);
    fb_info("/dev/fb0", &cache_width, &cache_height);
    mWidth = cache_width;
    mHeight = cache_height;

    ctx->eglNativeWindow = (EGLNativeWindowType)createNativeWindow(mWidth, mHeight);

    // assert(eglGetError() == EGL_SUCCESS);
    EGLint ContextAttribList[] = {EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE};
    if (miscParams)
    {
        NameValuePairList::const_iterator opt;
        NameValuePairList::const_iterator end = miscParams->end();
        if ((opt = miscParams->find("sharedGLContext")) != end && StringConverter::parseBool(opt->second))
        {
            ctx->eglcontext = eglGetCurrentContext();
            if (ctx->eglcontext)
            {
                ctx->eglcontext = eglCreateContext(ctx->egldisplay, ctx->eglconfig, eglGetCurrentContext(), ContextAttribList);
                printf("shared eglcontext\n");
            }
            else
            {
                ctx->eglcontext = eglCreateContext(ctx->egldisplay, ctx->eglconfig, 0, ContextAttribList);
                printf("shared eglcontext fail,main GlContext is null!,create noshared context\n");
            }
        }
        else
        {
            ctx->eglcontext = eglCreateContext(ctx->egldisplay, ctx->eglconfig, 0, ContextAttribList);
        }

        if ((opt = miscParams->find("offScreen")) != end && StringConverter::parseBool(opt->second))
        {
            EGLint surfaceAttribs[] = {EGL_WIDTH, static_cast<EGLint>(width), EGL_HEIGHT, static_cast<EGLint>(height),
                                       EGL_NONE};
            ctx->eglsurface = eglCreatePbufferSurface(ctx->egldisplay, ctx->eglconfig, surfaceAttribs);
            printf("offScreen render\n");
        }
        else
        {
            ctx->eglsurface = eglCreateWindowSurface(ctx->egldisplay, ctx->eglconfig, ctx->eglNativeWindow, NULL);
        }
    }
    else
    {
        ctx->eglcontext = eglCreateContext(ctx->egldisplay, ctx->eglconfig, 0, ContextAttribList);
        ctx->eglsurface = eglCreateWindowSurface(ctx->egldisplay, ctx->eglconfig, ctx->eglNativeWindow, NULL);
    }

    mEglSurface = ctx->eglsurface;
    mContext = createEGLContext(ctx->eglcontext);
    mContext->setCurrent();

    // assert(eglGetError() == EGL_SUCCESS);
    eglMakeCurrent(ctx->egldisplay, ctx->eglsurface, ctx->eglsurface, ctx->eglcontext);
    // assert(eglGetError() == EGL_SUCCESS);
    glEnable(GL_BLEND);
    // glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    // glBlendFunc(GL_DST_ALPHA, GL_ONE_MINUS_DST_ALPHA);

    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // glDisable(GL_DEPTH_TEST);
    // glDisable(GL_SCISSOR_TEST);
    eglSwapInterval(ctx->egldisplay, 1);
    eglSwapBuffers(mEglDisplay, mEglSurface);

    printf("*****************************T507EGLWindow %d***********************************\n", __LINE__);
    mActive = true;
    mClosed = false;
    mAutoUpdate = true;
    EGLWindow::setVSyncEnabled(true);
}

} // namespace Ogre
