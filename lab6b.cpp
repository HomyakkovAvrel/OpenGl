#ifdef _WIN32
#include <windows.h>
#endif
#include <GL/glut.h>
#include <iostream>
#include <algorithm>

float angleX = 25.0f;
float angleY = -30.0f;
float cameraDist = 14.0f; 

bool isRotating = false;
bool isZooming = false;
int lastMouseX = 0;
int lastMouseY = 0;

int displayMode = 3;      // 1 - окружность, 2 - сфера, 3 - оба объекта
bool wireframe = false;   // true - каркас, false - закрашенная поверхность
bool showControl = true;  // показывать ли контрольные точки и сетку

const GLfloat R = 2.8284f;
const GLfloat H = (4.0f / 3.0f) * R;

GLfloat upperCircle[4][3] = {
    {-R, 0.0f, 0.0f},
    {-R,  H,   0.0f},
    { R,  H,   0.0f},
    { R, 0.0f, 0.0f}
};

GLfloat lowerCircle[4][3] = {
    { R, 0.0f, 0.0f},
    { R, -H,   0.0f},
    {-R, -H,   0.0f},
    {-R, 0.0f, 0.0f}
};

GLfloat upperSphere[4][4][3] = {
    {{ 2, -2, 0}, { 3, -1, 0}, { 3,  1, 0}, { 2,  2, 0}},
    {{ 1, -3, 0}, { 2, -3, 5}, { 2,  3, 5}, { 1,  3, 0}},
    {{-1, -3, 0}, {-2, -3, 5}, {-2,  3, 5}, {-1,  3, 0}},
    {{-2, -2, 0}, {-3, -1, 0}, {-3,  1, 0}, {-2,  2, 0}}
};

GLfloat lowerSphere[4][4][3] = {
    {{ 2, -2, 0}, { 3, -1,  0}, { 3,  1,  0}, { 2,  2, 0}},
    {{ 1, -3, 0}, { 2, -3, -5}, { 2,  3, -5}, { 1,  3, 0}},
    {{-1, -3, 0}, {-2, -3, -5}, {-2,  3, -5}, {-1,  3, 0}},
    {{-2, -2, 0}, {-3, -1,  0}, {-3,  1,  0}, {-2,  2, 0}}
};

void clampCameraDist() {
    if (cameraDist < 3.0f)  cameraDist = 3.0f;
    if (cameraDist > 50.0f) cameraDist = 50.0f;
}

void drawBezierCurve(GLfloat ctrlPts[4][3], float r, float g, float b) {
    glDisable(GL_LIGHTING);

    glMap1f(GL_MAP1_VERTEX_3, 0.0f, 1.0f, 3, 4, &ctrlPts[0][0]);
    glEnable(GL_MAP1_VERTEX_3);

    glColor3f(r, g, b);
    glLineWidth(2.5f);
    glBegin(GL_LINE_STRIP);
    for (int i = 0; i <= 60; ++i) {
        glEvalCoord1f((GLfloat)i / 60.0f);
    }
    glEnd();

    if (showControl) {
        glPointSize(6.0f);
        glColor3f(1.0f, 1.0f, 0.0f);
        glBegin(GL_POINTS);
        for (int i = 0; i < 4; ++i) glVertex3fv(ctrlPts[i]);
        glEnd();
    }

    glDisable(GL_MAP1_VERTEX_3);
}

void drawBezierSurface(GLfloat ctrlPts[4][4][3], bool swapUV, float r, float g, float b) {
    if (wireframe) {
        glDisable(GL_LIGHTING);
    } else {
        glEnable(GL_LIGHTING);
    }

    if (!swapUV) {
        glMap2f(GL_MAP2_VERTEX_3,
                0.0f, 1.0f, 3, 4,
                0.0f, 1.0f, 12, 4,
                &ctrlPts[0][0][0]);
    } else {
        glMap2f(GL_MAP2_VERTEX_3,
                0.0f, 1.0f, 12, 4,
                0.0f, 1.0f, 3, 4,
                &ctrlPts[0][0][0]);
    }

    glEnable(GL_MAP2_VERTEX_3);
    glMapGrid2f(24, 0.0f, 1.0f, 24, 0.0f, 1.0f);

    glColor3f(r, g, b);
    glEvalMesh2(wireframe ? GL_LINE : GL_FILL, 0, 24, 0, 24);

    if (showControl) {
        glDisable(GL_LIGHTING);
        glPointSize(5.0f);
        glColor3f(1.0f, 0.8f, 0.0f);
        glBegin(GL_POINTS);
        for (int i = 0; i < 4; ++i)
            for (int j = 0; j < 4; ++j)
                glVertex3fv(ctrlPts[i][j]);
        glEnd();
    }

    glDisable(GL_MAP2_VERTEX_3);
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();

    gluLookAt(0.0, 0.0, cameraDist,
              0.0, 0.0, 0.0,
              0.0, 1.0, 0.0);

    glRotatef(angleX, 1.0f, 0.0f, 0.0f);
    glRotatef(angleY, 0.0f, 1.0f, 0.0f);

    if (displayMode == 1) {
        drawBezierCurve(upperCircle, 0.2f, 0.8f, 1.0f);
        drawBezierCurve(lowerCircle, 1.0f, 0.4f, 0.4f);
    } else if (displayMode == 2) {
        drawBezierSurface(upperSphere, false, 0.2f, 0.7f, 1.0f);
        drawBezierSurface(lowerSphere, true,  0.9f, 0.4f, 0.3f);
    } else {
        glPushMatrix();
        glTranslatef(-4.2f, 0.0f, 0.0f);
        drawBezierCurve(upperCircle, 0.2f, 0.8f, 1.0f);
        drawBezierCurve(lowerCircle, 1.0f, 0.4f, 0.4f);
        glPopMatrix();

        glPushMatrix();
        glTranslatef(4.2f, 0.0f, 0.0f);
        drawBezierSurface(upperSphere, false, 0.2f, 0.7f, 1.0f);
        drawBezierSurface(lowerSphere, true,  0.9f, 0.4f, 0.3f);
        glPopMatrix();
    }

    glutSwapBuffers();
}

void reshape(int w, int h) {
    if (h == 0) h = 1;
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0, (double)w / h, 0.5, 200.0);
    glMatrixMode(GL_MODELVIEW);
}

void mouse(int button, int state, int x, int y) {
    if (button == GLUT_LEFT_BUTTON) {
        isRotating = (state == GLUT_DOWN);
        lastMouseX = x;
        lastMouseY = y;
    } else if (button == GLUT_RIGHT_BUTTON) {
        isZooming = (state == GLUT_DOWN);
        lastMouseY = y;
    } else if (button == 3 && state == GLUT_DOWN) {
        cameraDist -= 1.0f;
        clampCameraDist();
        glutPostRedisplay();
    } else if (button == 4 && state == GLUT_DOWN) { 
        cameraDist += 1.0f;
        clampCameraDist();
        glutPostRedisplay();
    }
}

void motion(int x, int y) {
    if (isRotating) {
        angleY += (x - lastMouseX) * 0.5f;
        angleX += (y - lastMouseY) * 0.5f;
        lastMouseX = x;
        lastMouseY = y;
        glutPostRedisplay();
    } else if (isZooming) {
        cameraDist += (y - lastMouseY) * 0.1f;
        clampCameraDist();
        lastMouseY = y;
        glutPostRedisplay();
    }
}

void keyboard(unsigned char key, int x, int y) {
    switch (key) {
        case '1': displayMode = 1; break;
        case '2': displayMode = 2; break;
        case '3': displayMode = 3; break;
        case 'w': case 'W': wireframe = !wireframe; break;
        case 'c': case 'C': showControl = !showControl; break;
        case '+': case '=': cameraDist -= 1.0f; clampCameraDist(); break;
        case '-': case '_': cameraDist += 1.0f; clampCameraDist(); break;
        case 27: exit(0); break;
    }
    glutPostRedisplay();
}

void init() {
    glClearColor(0.1f, 0.1f, 0.15f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_AUTO_NORMAL);
    glEnable(GL_NORMALIZE);

    GLfloat lightPos[]  = {5.0f, 7.0f, 10.0f, 1.0f};
    GLfloat lightAmb[]  = {0.2f, 0.2f, 0.2f, 1.0f};
    GLfloat lightDif[]  = {0.9f, 0.9f, 0.9f, 1.0f};
    GLfloat lightSpec[] = {1.0f, 1.0f, 1.0f, 1.0f};

    glLightfv(GL_LIGHT0, GL_POSITION, lightPos);
    glLightfv(GL_LIGHT0, GL_AMBIENT,  lightAmb);
    glLightfv(GL_LIGHT0, GL_DIFFUSE,  lightDif);
    glLightfv(GL_LIGHT0, GL_SPECULAR, lightSpec);
    glEnable(GL_LIGHT0);

    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

    GLfloat matSpec[] = {0.5f, 0.5f, 0.5f, 1.0f};
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, matSpec);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 40.0f);
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(900, 600);
    glutCreateWindow("lab 6");

    init();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutMouseFunc(mouse);
    glutMotionFunc(motion);
    glutKeyboardFunc(keyboard);

    glutMainLoop();
    return 0;
}