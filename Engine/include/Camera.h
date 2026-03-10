#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

class Camera {
public:
    Camera();
    void SetViewport(int w, int h);
    void SetTarget(const glm::vec3& t);

    void OnMouseDown(int x, int y, int btn);  // 0=left,1=right,2=middle
    void OnMouseMove(int x, int y);
    void OnMouseUp  (int x, int y, int btn);
    void OnScroll   (float delta);

    glm::mat4 View()       const;
    glm::mat4 Proj()       const;
    glm::mat4 ViewProj()   const { return Proj() * View(); }
    glm::vec3 Position()   const;

    // Unproject screen pixel → world-space ray (origin + direction)
    void GetRay(int sx, int sy, glm::vec3& origin, glm::vec3& dir) const;

private:
    float     m_az  = 0.4f;   // azimuth  (radians)
    float     m_el  = 0.4f;   // elevation(radians)
    float     m_dist= 6.0f;   // distance from target
    glm::vec3 m_target{2.f, 0.5f, 0.5f};
    int       m_w   = 800, m_h = 600;
    bool      m_drag= false;
    int       m_btn = -1, m_lx = 0, m_ly = 0;
};
