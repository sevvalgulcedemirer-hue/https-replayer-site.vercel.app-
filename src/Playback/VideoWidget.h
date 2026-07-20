#pragma once

#include <QOpenGLWidget>

struct mpv_render_context;
class PlaybackEngine;

/**
 * VideoWidget renders mpv's video output into a QOpenGLWidget using the
 * libmpv render API (MPV_RENDER_API_TYPE_OPENGL).
 */
class VideoWidget : public QOpenGLWidget
{
    Q_OBJECT

public:
    explicit VideoWidget(PlaybackEngine *engine, QWidget *parent = nullptr);
    ~VideoWidget() override;

signals:
    void doubleClicked();
    void mouseMoved();

protected:
    void initializeGL() override;
    void paintGL() override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;

private slots:
    void maybeUpdate();

private:
    static void onMpvRedraw(void *ctx);
    static void *getProcAddress(void *ctx, const char *name);

    PlaybackEngine *m_engine = nullptr;
    mpv_render_context *m_renderContext = nullptr;
};
