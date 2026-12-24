#include <GL/freeglut.h>

int mode = 1;
bool wireframe = false;

float angleX = 25.0f;
float angleY = -35.0f;

// 1. Контрольные точки для приближения окружности двумя кубическими кривыми Безье (R = 3)
// Для полуокружности смещение по Y равно (4/3) * R = 4
GLfloat circleTop[4][3] = {
    {-3.0f, 0.0f, 0.0f},
    {-3.0f, 4.0f, 0.0f},
    { 3.0f, 4.0f, 0.0f},
    { 3.0f, 0.0f, 0.0f}
};

GLfloat circleBottom[4][3] = {
    {-3.0f,  0.0f, 0.0f},
    {-3.0f, -4.0f, 0.0f},
    { 3.0f, -4.0f, 0.0f},
    { 3.0f,  0.0f, 0.0f}
};

// 2. Контрольные точки (сетка 4x4) для двух поверхностей Безье, приближающих сферу
// Верхняя полусфера (z >= 0) — 16 уникальных точек из условия
GLfloat sphereUpper[4][4][3] = {
    { { 2.0f, -2.0f, 0.0f}, { 3.0f, -1.0f, 0.0f}, { 3.0f,  1.0f, 0.0f}, { 2.0f,  2.0f, 0.0f} },
    { { 1.0f, -3.0f, 0.0f}, { 2.0f, -3.0f, 5.0f}, { 2.0f,  3.0f, 5.0f}, { 1.0f,  3.0f, 0.0f} },
    { {-1.0f, -3.0f, 0.0f}, {-2.0f, -3.0f, 5.0f}, {-2.0f,  3.0f, 5.0f}, {-1.0f,  3.0f, 0.0f} },
    { {-2.0f, -2.0f, 0.0f}, {-3.0f, -1.0f, 0.0f}, {-3.0f,  1.0f, 0.0f}, {-2.0f,  2.0f, 0.0f} }
};

// Нижняя полусфера (z <= 0) — отражение по оси Z
GLfloat sphereLower[4][4][3] = {
    { { 2.0f, -2.0f, 0.0f}, { 3.0f, -1.0f,  0.0f}, { 3.0f,  1.0f,  0.0f}, { 2.0f,  2.0f, 0.0f} },
    { { 1.0f, -3.0f, 0.0f}, { 2.0f, -3.0f, -5.0f}, { 2.0f,  3.0f, -5.0f}, { 1.0f,  3.0f, 0.0f} },
    { {-1.0f, -3.0f, 0.0f}, {-2.0f, -3.0f, -5.0f}, {-2.0f,  3.0f, -5.0f}, {-1.0f,  3.0f, 0.0f} },
    { {-2.0f, -2.0f, 0.0f}, {-3.0f, -1.0f,  0.0f}, {-3.0f,  1.0f,  0.0f}, {-2.0f,  2.0f, 0.0f} }
};

void init() {
    glClearColor(0.12f, 0.13f, 0.16f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_AUTO_NORMAL);
    glEnable(GL_NORMALIZE);

    // Настройка освещения для объёмного отображения сферы
    GLfloat lightPos[]     = { 5.0f, 6.0f, 8.0f, 1.0f };
    GLfloat lightAmbient[] = { 0.25f, 0.25f, 0.25f, 1.0f };
    GLfloat lightDiffuse[] = { 0.85f, 0.85f, 0.85f, 1.0f };

    glLightfv(GL_LIGHT0, GL_POSITION, lightPos);
    glLightfv(GL_LIGHT0, GL_AMBIENT, lightAmbient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, lightDiffuse);
    glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, GL_TRUE);

    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
}

void drawBezierCurve(GLfloat ctrlPoints[4][3], float r, float g, float b) {
    const int segments = 60;

    // Сама кривая Безье
    glMap1f(GL_MAP1_VERTEX_3, 0.0f, 1.0f, 3, 4, &ctrlPoints[0][0]);
    glEnable(GL_MAP1_VERTEX_3);

    glColor3f(r, g, b);
    glLineWidth(3.0f);
    glBegin(GL_LINE_STRIP);
    for (int i = 0; i <= segments; ++i) {
        glEvalCoord1f(static_cast<GLfloat>(i) / segments);
    }
    glEnd();
    glDisable(GL_MAP1_VERTEX_3);

    // Контрольный многоугольник и опорные точки
    glColor3f(0.55f, 0.55f, 0.6f);
    glLineWidth(1.0f);
    glBegin(GL_LINE_STRIP);
    for (int i = 0; i < 4; ++i) {
        glVertex3fv(ctrlPoints[i]);
    }
    glEnd();

    glPointSize(6.0f);
    glColor3f(1.0f, 0.4f, 0.4f);
    glBegin(GL_POINTS);
    for (int i = 0; i < 4; ++i) {
        glVertex3fv(ctrlPoints[i]);
    }
    glEnd();
}

void drawCircle() {
    glDisable(GL_LIGHTING);

    // Координатные оси
    glColor3f(0.3f, 0.3f, 0.35f);
    glLineWidth(1.0f);
    glBegin(GL_LINES);
    glVertex3f(-4.5f, 0.0f, 0.0f); glVertex3f(4.5f, 0.0f, 0.0f);
    glVertex3f(0.0f, -4.5f, 0.0f); glVertex3f(0.0f, 4.5f, 0.0f);
    glEnd();

    // Две кривые Безье разными цветами, чтобы было видно разбиение
    drawBezierCurve(circleTop,    0.2f, 0.85f, 0.95f);
    drawBezierCurve(circleBottom, 0.95f, 0.75f, 0.2f);
}

void drawBezierSurface(GLfloat ctrlPoints[4][4][3], float r, float g, float b) {
    const int grid = 24;

    glMap2f(GL_MAP2_VERTEX_3,
            0.0f, 1.0f, 12, 4,
            0.0f, 1.0f, 3,  4,
            &ctrlPoints[0][0][0]);
    glEnable(GL_MAP2_VERTEX_3);
    glMapGrid2f(grid, 0.0f, 1.0f, grid, 0.0f, 1.0f);

    glColor3f(r, g, b);
    if (wireframe) {
        glDisable(GL_LIGHTING);
        glEvalMesh2(GL_LINE, 0, grid, 0, grid);
    } else {
        glEnable(GL_LIGHTING);
        glEvalMesh2(GL_FILL, 0, grid, 0, grid);
    }

    glDisable(GL_MAP2_VERTEX_3);
}

void drawSphere() {
    glRotatef(angleX, 1.0f, 0.0f, 0.0f);
    glRotatef(angleY, 0.0f, 1.0f, 0.0f);

    drawBezierSurface(sphereUpper, 0.25f, 0.75f, 0.95f);
    drawBezierSurface(sphereLower, 0.95f, 0.55f, 0.25f);
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();

    if (mode == 1) {
        gluLookAt(0.0, 0.0, 11.0,
                  0.0, 0.0, 0.0,
                  0.0, 1.0, 0.0);
        drawCircle();
    } else {
        gluLookAt(0.0, 0.0, 10.0,
                  0.0, 0.0, 0.0,
                  0.0, 1.0, 0.0);
        drawSphere();
    }

    glutSwapBuffers();
}

void reshape(int w, int h) {
    if (h == 0) h = 1;
    glViewport(0, 0, w, h);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0, (double)(w) / h, 0.1, 100.0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

void keyboard(unsigned char key, int, int) {
    switch (key) {
        case '1':
            mode = 1;
            glutSetWindowTitle("1 - Circle (2 Bezier curves)");
            break;
        case '2':
            mode = 2;
            glutSetWindowTitle("2 - Sphere (2 Bezier surfaces)");
            break;
        case 'w':
        case 'W':
            wireframe = !wireframe;
            break;
        case 27: // Esc
            exit(0);
    }
    glutPostRedisplay();
}

void specialKeys(int key, int, int) {
    const float step = 5.0f;
    switch (key) {
        case GLUT_KEY_UP:    angleX -= step; break;
        case GLUT_KEY_DOWN:  angleX += step; break;
        case GLUT_KEY_LEFT:  angleY -= step; break;
        case GLUT_KEY_RIGHT: angleY += step; break;
    }
    glutPostRedisplay();
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(800, 600);
    glutCreateWindow("1 - Circle (2 Bezier curves)");

    init();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(specialKeys);

    glutMainLoop();
    return 0;
}