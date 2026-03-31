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

#ifndef __T507EGLWindow_H__
#define __T507EGLWindow_H__
#include "OgreEGLWindow.h"
#include "OgreT507EGLSupport.h"
#include "fbinfo.h"
#include <EGL/egl.h>
#include <GLES2/gl2.h>
#include <GLES2/gl2ext.h>

#ifndef EGL_COVERAGE_BUFFERS_NV
#define EGL_COVERAGE_BUFFERS_NV 0x30E0
#endif

#ifndef EGL_COVERAGE_SAMPLES_NV
#define EGL_COVERAGE_SAMPLES_NV 0x30E1
#endif

// typedef struct _egl_devices_fb_context_t
// {
//     EGLint numconfigs;
//     EGLDisplay egldisplay;
//     EGLConfig eglconfig;
//     EGLSurface eglsurface;
//     EGLContext eglcontext;
//     EGLNativeWindowType eglNativeWindow;
//     EGLNativeDisplayType eglNativeDisplayType;
// } egl_devices_fb_context_t;
class egl_devices_fb_context_t
{
public:
    EGLint numconfigs;
    EGLDisplay egldisplay;
    EGLConfig eglconfig;
    EGLSurface eglsurface;
    EGLContext eglcontext;
    EGLNativeWindowType eglNativeWindow;
    EGLNativeDisplayType eglNativeDisplayType;
};

namespace Ogre
{
class _OgreExport T507EGLWindow : public EGLWindow
{
private:
    egl_devices_fb_context_t fb_context;

public:
    T507EGLWindow(T507EGLSupport* glsupport);
    void destroy();
    void create(const String& name, unsigned int width, unsigned int height, bool fullScreen,
                const NameValuePairList* miscParams) override;
    void swapBuffers() override;
};
} // namespace Ogre

#endif
