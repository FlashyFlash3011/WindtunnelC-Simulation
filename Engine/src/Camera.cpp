#include "Camera.h"
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>

Camera::Camera() = default;

void Camera::SetViewport(int w, int h) { m_w = w; m_h = h; }
void Camera::SetTarget(const glm::vec3& t) { m_target = t; }

void Camera::OnMouseDown(int x, int y, int btn) {
    m_drag = true; m_btn = btn; m_lx = x; m_ly = y;
}

void Camera::OnMouseMove(int x, int y) {
    if (!m_drag) return;
    int dx = x - m_lx, dy = y - m_ly;
    m_lx = x; m_ly = y;

    if (m_btn == 1) { // right-drag: orbit
        m_az -= dx * 0.006f;
        m_el -= dy * 0.006f;
        m_el  = std::clamp(m_el, -1.5f, 1.5f);
    } else if (m_btn == 2) { // middle-drag: pan
        glm::vec3 right = glm::normalize(glm::cross(
            Position() - m_target, glm::vec3(0,1,0)));
        glm::vec3 up = glm::vec3(0,1,0);
        float scale = m_dist * 0.002f;
        m_target -= right * (float)dx * scale;
        m_target += up    * (float)dy * scale;
    }
}

void Camera::OnMouseUp(int x, int y, int btn) {
    (void)x; (void)y; (void)btn;
    m_drag = false; m_btn = -1;
}

void Camera::OnScroll(float delta) {
    m_dist *= (1.0f - delta * 0.12f);
    m_dist = std::clamp(m_dist, 0.3f, 80.0f);
}

glm::vec3 Camera::Position() const {
    return m_target + m_dist * glm::vec3(
        cosf(m_el) * sinf(m_az),
        sinf(m_el),
        cosf(m_el) * cosf(m_az));
}

glm::mat4 Camera::View() const {
    return glm::lookAt(Position(), m_target, glm::vec3(0,1,0));
}

glm::mat4 Camera::Proj() const {
    float aspect = (m_h > 0) ? (float)m_w / (float)m_h : 1.f;
    return glm::perspective(glm::radians(60.f), aspect, 0.01f, 500.f);
}

void Camera::GetRay(int sx, int sy, glm::vec3& origin, glm::vec3& dir) const {
    // NDC
    float ndcX =  (2.f * sx / m_w) - 1.f;
    float ndcY = -(2.f * sy / m_h) + 1.f;

    glm::mat4 invVP = glm::inverse(Proj() * View());
    glm::vec4 near4 = invVP * glm::vec4(ndcX, ndcY, -1.f, 1.f);
    glm::vec4 far4  = invVP * glm::vec4(ndcX, ndcY,  1.f, 1.f);
    glm::vec3 nearPt = glm::vec3(near4) / near4.w;
    glm::vec3 farPt  = glm::vec3(far4)  / far4.w;

    origin = nearPt;
    dir    = glm::normalize(farPt - nearPt);
}
