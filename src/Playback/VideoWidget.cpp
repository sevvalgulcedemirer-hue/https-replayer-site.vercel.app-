#include "VideoWidget.h"

#include "PlaybackEngine.h"

#include <mpv/client.h>
#include <mpv/render_gl.h>

#include <QMetaObject>
#include <QMouseEvent>
#include <QOpenGLContext>

VideoWidget::VideoWidget(PlaybackEngine *engine, QWidget *parent)
    : QOpenGLWidget(parent)
    , m_engine(engine)
{
    setMouseTracking(true);
    setFocusPolicy(Qt::NoFocus);
    setMinimumSize(320, 180);
}

VideoWidget::~VideoWidget()
{
    makeCurrent();
    if (m_renderContext) {
        mpv_render_context_set_update_callback(m_renderContext, nullptr, nullptr);
        mpv_render_context_free(m_renderContext);
        m_renderContext = nullptr;
    }
    doneCurrent();
}

void *VideoWidget::getProcAddress(void *ctx, const char *name)
{
    Q_UNUSED(ctx);
    QOpenGLContext *glContext = QOpenGLContext::currentContext();
    if (!glContext)
        return nullptr;
    return reinterpret_cast<void *>(glContext->getProcAddress(name));
}

void VideoWidget::onMpvRedraw(void *ctx)
{
    // Called from mpv's render thread: queue a repaint on the GUI thread.
    auto *self = static_cast<VideoWidget *>(ctx);
    QMetaObject::invokeMethod(self, "maybeUpdate", Qt::QueuedConnection);
}

void VideoWidget::maybeUpdate()
{
    update();
}

void VideoWidget::initializeGL()
{
    mpv_opengl_init_params glInitParams{};
    glInitParams.get_proc_address = &VideoWidget::getProcAddress;
    glInitParams.get_proc_address_ctx = nullptr;

    int advancedControl = 1;

    mpv_render_param params[]{
        {MPV_RENDER_PARAM_API_TYPE,
         const_cast<char *>(MPV_RENDER_API_TYPE_OPENGL)},
        {MPV_RENDER_PARAM_OPENGL_INIT_PARAMS, &glInitParams},
        {MPV_RENDER_PARAM_ADVANCED_CONTROL, &advancedControl},
        {MPV_RENDER_PARAM_INVALID, nullptr},
    };

    if (mpv_render_context_create(&m_renderContext,
                                  m_engine->mpvHandle(), params) < 0) {
        qFatal("Failed to initialize mpv render context");
    }

    mpv_render_context_set_update_callback(m_renderContext,
                                           &VideoWidget::onMpvRedraw, this);
}

void VideoWidget::paintGL()
{
    if (!m_renderContext)
        return;

    const qreal dpr = devicePixelRatio();

    mpv_opengl_fbo fbo{};
    fbo.fbo = int(defaultFramebufferObject());
    fbo.w = int(width() * dpr);
    fbo.h = int(height() * dpr);

    int flipY = 1;

    mpv_render_param params[]{
        {MPV_RENDER_PARAM_OPENGL_FBO, &fbo},
        {MPV_RENDER_PARAM_FLIP_Y, &flipY},
        {MPV_RENDER_PARAM_INVALID, nullptr},
    };

    mpv_render_context_render(m_renderContext, params);
}

void VideoWidget::mouseDoubleClickEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton)
        emit doubleClicked();
    QOpenGLWidget::mouseDoubleClickEvent(event);
}

void VideoWidget::mouseMoveEvent(QMouseEvent *event)
{
    emit mouseMoved();
    QOpenGLWidget::mouseMoveEvent(event);
}
