#include <GL/glut.h>
#include <cmath>
#include <cstdlib>
#include <vector>

const float PI = 3.14159265f;

const int   STEPS = 5;
const float SW = 1.0f, SH = 0.5f, SD = 3.0f;      // ширина, высота, глубина ступени

const float WALL_Z = -5.0f;
const float RX = 2.3f, RY = 2.5f, RW = 1.9f, RH = 1.6f;   // прямоугольник: центр, полуразмеры
const float EX = 2.3f,  EY = 2.5f, EA = 2.1f,  EB = 1.6f;   // эллипс: центр, полуоси

float lightPos[4] = {-3.0f, 9.0f, 2.0f, 1.0f};
float angle = 0.0f;
int   mirrorMode = 0;          

float camYaw = 0, camPitch = 15, camDist = 13;
const float camTarget[3] = {2.5f, 1.8f, -1.0f};
int lastX, lastY;
bool dragging = false;

struct Quad { float o[3], u[3], w[3], n[3], c[3]; };

Quad mkQuad(float ox, float oy, float oz, float ux, float uy, float uz,
            float wx, float wy, float wz, float nx, float ny, float nz,
            float r, float g, float b)
{
    Quad q = {{ox, oy, oz}, {ux, uy, uz}, {wx, wy, wz}, {nx, ny, nz}, {r, g, b}};
    return q;
}

void drawQuad(const Quad& q)
{
    const int N = 8;                       
    glColor3fv(q.c);
    glNormal3fv(q.n);
    glBegin(GL_QUADS);
    for (int i = 0; i < N; ++i)
        for (int j = 0; j < N; ++j) {
            float s[2] = {(float)i / N, (float)(i + 1) / N};
            float t[2] = {(float)j / N, (float)(j + 1) / N};
            int si[4] = {0, 1, 1, 0}, ti[4] = {0, 0, 1, 1};
            for (int k = 0; k < 4; ++k)
                glVertex3f(q.o[0] + s[si[k]] * q.u[0] + t[ti[k]] * q.w[0],
                           q.o[1] + s[si[k]] * q.u[1] + t[ti[k]] * q.w[1],
                           q.o[2] + s[si[k]] * q.u[2] + t[ti[k]] * q.w[2]);
        }
    glEnd();
}

std::vector<Quad> receivers;   
std::vector<Quad> others;      
Quad wall;

void buildScene()
{
    receivers.push_back(mkQuad(-3, 0, WALL_Z,  11, 0, 0,  0, 0, 11,  0, 1, 0,  0.55f, 0.55f, 0.60f));
    for (int i = 0; i < STEPS; ++i) {
        float x0 = i * SW, y0 = i * SH, y1 = (i + 1) * SH;
        receivers.push_back(mkQuad(x0, y1, -SD / 2,  SW, 0, 0,  0, 0, SD,  0, 1, 0,  0.80f, 0.70f, 0.50f));
        receivers.push_back(mkQuad(x0, y0, -SD / 2,  0, SH, 0,  0, 0, SD,  -1, 0, 0,  0.70f, 0.50f, 0.35f));
        others.push_back(mkQuad(x0, 0,  SD / 2,  SW, 0, 0,  0, y1, 0,  0, 0,  1,  0.6f, 0.5f, 0.4f));
        others.push_back(mkQuad(x0, 0, -SD / 2,  SW, 0, 0,  0, y1, 0,  0, 0, -1,  0.6f, 0.5f, 0.4f));
    }
    others.push_back(mkQuad(STEPS * SW, 0, -SD / 2,  0, 0, SD,  0, STEPS * SH, 0,  1, 0, 0,  0.6f, 0.5f, 0.4f));
    wall = mkQuad(-3, 0, WALL_Z,  11, 0, 0,  0, 6, 0,  0, 0, 1,  0.45f, 0.40f, 0.50f);
}

void drawObject()
{
    glPushMatrix();
    glTranslatef(2.0f, 3.0f, 0.0f);
    glRotatef(angle, 0, 1, 0);
    glutSolidTeapot(0.6);
    glPopMatrix();
}

void shadowMatrix(const float plane[4], const float L[4], float m[16])
{
    float dot = 0;
    for (int k = 0; k < 4; ++k) dot += plane[k] * L[k];
    for (int j = 0; j < 4; ++j)
        for (int i = 0; i < 4; ++i)
            m[j * 4 + i] = (i == j ? dot : 0.0f) - L[i] * plane[j];
}

void drawShadowOnQuad(const Quad& q)
{
    float plane[4] = {q.n[0], q.n[1], q.n[2],
                      -(q.n[0] * q.o[0] + q.n[1] * q.o[1] + q.n[2] * q.o[2])};
    float m[16];
    shadowMatrix(plane, lightPos, m);

    glStencilFunc(GL_EQUAL, 1, 0xFF);
    glStencilOp(GL_KEEP, GL_KEEP, GL_INCR);

    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0, 0, 0, 0.55f);

    glPushMatrix();
    glMultMatrixf(m);
    drawObject();
    glPopMatrix();

    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
}

void drawStairs()
{
    for (size_t i = 0; i < others.size(); ++i)    drawQuad(others[i]);
    for (size_t i = 0; i < receivers.size(); ++i) drawQuad(receivers[i]);
}

void drawStairsWithShadow()
{
    for (size_t i = 0; i < others.size(); ++i) drawQuad(others[i]);

    glEnable(GL_STENCIL_TEST);
    for (size_t i = 0; i < receivers.size(); ++i) {
        glClear(GL_STENCIL_BUFFER_BIT);
        glStencilFunc(GL_ALWAYS, 1, 0xFF);          
        glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
        drawQuad(receivers[i]);
        drawShadowOnQuad(receivers[i]);            
    }
    glDisable(GL_STENCIL_TEST);
}

void drawMirrorShapes(float z)
{
    if (mirrorMode == 0) {
        glBegin(GL_QUADS);                        
        glVertex3f(RX - RW, RY - RH, z);
        glVertex3f(RX + RW, RY - RH, z);
        glVertex3f(RX + RW, RY + RH, z);
        glVertex3f(RX - RW, RY + RH, z);
        glEnd();
    } else {
        glBegin(GL_TRIANGLE_FAN);                
        glVertex3f(EX, EY, z);
        for (int i = 0; i <= 64; ++i) {
            float a = 2 * PI * i / 64;
            glVertex3f(EX + EA * cosf(a), EY + EB * sinf(a), z);
        }
        glEnd();
    }
}

void drawMirrors()
{
    glClear(GL_STENCIL_BUFFER_BIT);
    glEnable(GL_STENCIL_TEST);
    glStencilFunc(GL_ALWAYS, 1, 0xFF);
    glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
    glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
    glDepthMask(GL_FALSE);
    drawMirrorShapes(WALL_Z + 0.01f);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDepthMask(GL_TRUE);

    glClear(GL_DEPTH_BUFFER_BIT);
    glStencilFunc(GL_EQUAL, 1, 0xFF);
    glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);

    glPushMatrix();
    GLdouble clip[4] = {0, 0, -1, WALL_Z};          
    glClipPlane(GL_CLIP_PLANE0, clip);
    glEnable(GL_CLIP_PLANE0);

    glTranslatef(0, 0, WALL_Z);                    
    glScalef(1, 1, -1);
    glTranslatef(0, 0, -WALL_Z);
    glLightfv(GL_LIGHT0, GL_POSITION, lightPos);    

    drawStairs();
    drawObject();

    glDisable(GL_CLIP_PLANE0);
    glPopMatrix();
    glLightfv(GL_LIGHT0, GL_POSITION, lightPos);

    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glColor4f(0.55f, 0.75f, 1.0f, 0.12f);
    drawMirrorShapes(WALL_Z + 0.01f);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);

    glDisable(GL_STENCIL_TEST);
}

void display()
{
    glClearColor(0.08f, 0.10f, 0.16f, 1);
    glClearStencil(0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    float y = camYaw * PI / 180, p = camPitch * PI / 180;
    gluLookAt(camTarget[0] + camDist * cosf(p) * sinf(y),
              camTarget[1] + camDist * sinf(p),
              camTarget[2] + camDist * cosf(p) * cosf(y),
              camTarget[0], camTarget[1], camTarget[2], 0, 1, 0);
    glLightfv(GL_LIGHT0, GL_POSITION, lightPos);

    drawQuad(wall);
    drawStairsWithShadow();
    glColor3f(0.85f, 0.25f, 0.2f);
    drawObject();
    drawMirrors();

    glutSwapBuffers();
}

void reshape(int w, int h)
{
    if (h == 0) h = 1;
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(50, (double)w / h, 0.5, 100);
    glMatrixMode(GL_MODELVIEW);
}

void keyboard(unsigned char key, int, int)
{
    if (key == 27) exit(0);
    if (key == '1') mirrorMode = 0;
    if (key == '2') mirrorMode = 1;
    if (key == 'm' || key == 'M' || key == ' ') mirrorMode = 1 - mirrorMode;
    glutPostRedisplay();
}

void mouse(int button, int state, int x, int y)
{
    if (button == GLUT_LEFT_BUTTON) { dragging = (state == GLUT_DOWN); lastX = x; lastY = y; }
}

void motion(int x, int y)
{
    if (!dragging) return;
    camYaw   -= (x - lastX) * 0.4f;
    camPitch += (y - lastY) * 0.4f;
    lastX = x; lastY = y;
    if (camPitch < 2)  camPitch = 2;
    if (camPitch > 85) camPitch = 85;
    if (camYaw < -70)  camYaw = -70;              
    if (camYaw >  70)  camYaw =  70;
    glutPostRedisplay();
}

void timer(int)
{
    angle += 0.1f;
    glutPostRedisplay();
    glutTimerFunc(16, timer, 0);
}

int main(int argc, char** argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH | GLUT_STENCIL);   
    glutInitWindowSize(1000, 700);
    glutCreateWindow("stencil");

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_NORMALIZE);
    glEnable(GL_COLOR_MATERIAL);
    GLfloat amb[] = {0.25f, 0.25f, 0.25f, 1}, dif[] = {1, 1, 1, 1}, spec[] = {0.6f, 0.6f, 0.6f, 1};
    glLightfv(GL_LIGHT0, GL_AMBIENT, amb);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, dif);
    glLightfv(GL_LIGHT0, GL_SPECULAR, spec);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, spec);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 40);

    buildScene();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutMouseFunc(mouse);
    glutMotionFunc(motion);
    glutTimerFunc(16, timer, 0);
    glutMainLoop();
    return 0;
}