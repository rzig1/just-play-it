#include "MpvItem.h"
#include "Player.h"
#include <QGuiApplication>
#include <QOpenGLContext>
#include <QOpenGLFramebufferObject>
#include <QtGui/qguiapplication_platform.h>
#include <mpv/render_gl.h>

namespace {
class MpvRenderer : public QQuickFramebufferObject::Renderer
{
public:
    explicit MpvRenderer(Player *player) : m_player(player), m_mpv(player->handle()) {}
    ~MpvRenderer() override
    {
        if (!m_context) return;
        mpv_render_context_set_update_callback(m_context, nullptr, nullptr);
        mpv_render_context_free(m_context);
    }

    QOpenGLFramebufferObject *createFramebufferObject(const QSize &size) override
    {
        if (!m_context) createContext();
        return new QOpenGLFramebufferObject(size);
    }

    void render() override
    {
        if (!m_context) return;
        QOpenGLFramebufferObject *fbo = framebufferObject();
        mpv_opengl_fbo target{int(fbo->handle()), fbo->width(), fbo->height(), 0};
        int flip = 0, block = 0; // never stall the UI's render thread waiting for a video frame
        mpv_render_param params[] = {{MPV_RENDER_PARAM_OPENGL_FBO, &target},
                                     {MPV_RENDER_PARAM_FLIP_Y, &flip},
                                     {MPV_RENDER_PARAM_BLOCK_FOR_TARGET_TIME, &block},
                                     {MPV_RENDER_PARAM_INVALID, nullptr}};
        mpv_render_context_render(m_context, params);
    }

private:
    void createContext()
    {
        mpv_opengl_init_params gl{[](void *, const char *name) -> void * {
                                      auto *ctx = QOpenGLContext::currentContext();
                                      return ctx ? reinterpret_cast<void *>(ctx->getProcAddress(name)) : nullptr;
                                  },
                                  nullptr};
        QVarLengthArray<mpv_render_param, 4> params{
            {MPV_RENDER_PARAM_API_TYPE, const_cast<char *>(MPV_RENDER_API_TYPE_OPENGL)},
            {MPV_RENDER_PARAM_OPENGL_INIT_PARAMS, &gl}};
        // The native display lets mpv share VA-API surfaces with OpenGL instead of copying them.
#if QT_CONFIG(wayland)
        if (auto *wl = qGuiApp->nativeInterface<QNativeInterface::QWaylandApplication>())
            params.append({MPV_RENDER_PARAM_WL_DISPLAY, wl->display()});
#endif
#if QT_CONFIG(xcb)
        if (auto *x11 = qGuiApp->nativeInterface<QNativeInterface::QX11Application>())
            params.append({MPV_RENDER_PARAM_X11_DISPLAY, x11->display()});
#endif
        params.append({MPV_RENDER_PARAM_INVALID, nullptr});

        if (const int err = mpv_render_context_create(&m_context, m_mpv.get(), params.data()); err < 0) {
            qWarning("mpv renderer: %s", mpv_error_string(err));
            m_context = nullptr;
        } else {
            mpv_render_context_set_update_callback(
                m_context, [](void *p) { emit static_cast<Player *>(p)->frameReady(); }, m_player);
        }
        m_player->renderReady(); // audio still works without a renderer
    }

    Player *m_player;
    std::shared_ptr<mpv_handle> m_mpv; // keeps mpv alive until the render context is gone
    mpv_render_context *m_context = nullptr;
};
}

MpvItem::MpvItem(QQuickItem *parent) : QQuickFramebufferObject(parent)
{
    connect(Player::self(), &Player::frameReady, this, &QQuickItem::update, Qt::QueuedConnection);
}

QQuickFramebufferObject::Renderer *MpvItem::createRenderer() const { return new MpvRenderer(Player::self()); }
