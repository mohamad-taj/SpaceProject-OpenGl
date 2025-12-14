#include <iostream>
#include <cmath>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#define GLM_FORCE_RADIANS
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

const unsigned int SCR_WIDTH = 1200;
const unsigned int SCR_HEIGHT = 900;
#define PI 3.14159265358979323846

const float SUN_RADIUS = 3.0f;
const float EARTH_RADIUS = 0.5f;
const float EARTH_ORBIT = 25.0f;
const float MOON_RADIUS = 0.15f;
const float MOON_ORBIT = 1.5f;
const float MARS_RADIUS = 0.53f * EARTH_RADIUS;
const float MARS_ORBIT = EARTH_ORBIT * 2.0f;
const float MARS_YEAR_RATIO = 365.0f / 687.0f;

const float EARTH_YEAR_SPEED = 0.05f;
const float EARTH_DAY_SPEED = 5.0f;
const float MOON_ORBIT_SPEED = 1.0f;

float TimeScale = 1.0f;
float lastFrameTime = 0.0f;
bool solarEclipseActive = false;
bool lunarEclipseActive = false;
bool freezeMotion = false;

glm::vec3 cameraPos = glm::vec3(0.0f, 10.0f, 50.0f);
glm::vec3 cameraFront = glm::vec3(0.0f, 0.0f, -1.0f);
float cameraYaw = -90.0f;
float cameraPitch = 0.0f;
static float lastX = SCR_WIDTH / 2.0f;
static float lastY = SCR_HEIGHT / 2.0f;
static bool firstMouse = true;

// النجوم
std::vector<glm::vec3> starPositions;
std::vector<float> starBrightness;

void mouse_callback(GLFWwindow* window, double xpos, double ypos);
void processInput(GLFWwindow* window, float deltaTime);
void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void drawSphere(float radius, int slices, int stacks, const GLfloat* ambient, const GLfloat* diffuse, const GLfloat* specular, float shininess);
void drawOrbit(float radius);

int main()
{
    srand((unsigned int)time(0));
    for (int i = 0; i < 1200; i++) {
        float x = (rand() % 4000 - 2000) / 10.0f;
        float y = (rand() % 4000 - 2000) / 10.0f;
        float z = (rand() % 4000 - 2000) / 10.0f;
        starPositions.push_back(glm::vec3(x, y, z));
        starBrightness.push_back(0.6f + (rand() % 40) / 100.0f);
    }

    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Space", NULL, NULL);
    if (!window) { std::cout << "Failed to create GLFW window\n"; glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) { std::cout << "Failed to initialize GLAD\n"; return -1; }

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glColorMaterial(GL_FRONT, GL_AMBIENT_AND_DIFFUSE);

    while (!glfwWindowShouldClose(window))
    {
        float currentFrame = (float)glfwGetTime();
        float deltaTime = currentFrame - lastFrameTime;
        lastFrameTime = currentFrame;
        float simulationTime = currentFrame * TimeScale;

        processInput(window, deltaTime);

        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        glm::mat4 projection = glm::perspective(glm::radians(45.0f), (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 1000.0f);
        glMultMatrixf(glm::value_ptr(projection));

        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        glm::mat4 view = glm::lookAt(cameraPos, cameraPos + cameraFront, glm::vec3(0.0f, 1.0f, 0.0f));
        glMultMatrixf(glm::value_ptr(view));

        float earthX, earthZ, moonX_rel, moonZ_rel, marsX, marsZ;

        if (freezeMotion) {
            if (solarEclipseActive) {
                earthX = EARTH_ORBIT; earthZ = 0.0f;
                moonX_rel = -MOON_ORBIT; moonZ_rel = 0.0f;
            }
            else if (lunarEclipseActive) {
                earthX = EARTH_ORBIT; earthZ = 0.0f;
                moonX_rel = MOON_ORBIT; moonZ_rel = 0.0f;
            }
            marsX = MARS_ORBIT * cos(-simulationTime * EARTH_YEAR_SPEED * MARS_YEAR_RATIO);
            marsZ = MARS_ORBIT * sin(-simulationTime * EARTH_YEAR_SPEED * MARS_YEAR_RATIO);
        }
        else {
            float earthAngle = -simulationTime * EARTH_YEAR_SPEED;
            float moonAngle = -simulationTime * MOON_ORBIT_SPEED;
            float marsAngle = -simulationTime * EARTH_YEAR_SPEED * MARS_YEAR_RATIO;

            earthX = EARTH_ORBIT * cos(earthAngle);
            earthZ = EARTH_ORBIT * sin(earthAngle);
            moonX_rel = MOON_ORBIT * cos(moonAngle);
            moonZ_rel = MOON_ORBIT * sin(moonAngle);
            marsX = MARS_ORBIT * cos(marsAngle);
            marsZ = MARS_ORBIT * sin(marsAngle);
        }

        // النجوم
        glDisable(GL_LIGHTING);
        glDisable(GL_DEPTH_TEST);
        glPointSize(1.8f);
        glBegin(GL_POINTS);
        for (size_t i = 0; i < starPositions.size(); i++) {
            glColor3f(starBrightness[i], starBrightness[i], starBrightness[i] + 0.2f);
            glVertex3f(starPositions[i].x, starPositions[i].y, starPositions[i].z);
        }
        glEnd();
        glEnable(GL_DEPTH_TEST);
        glEnable(GL_LIGHTING);
        glPushMatrix();
        GLfloat light_pos[] = { 0.0f, 0.0f, 0.0f, 1.0f };
        GLfloat light_ambient[] = { 0.2f, 0.2f, 0.2f, 1.0f };
        GLfloat light_diffuse[] = { 1.0f, 1.0f, 1.0f, 1.0f };
        GLfloat light_specular[] = { 1.0f, 1.0f, 1.0f, 1.0f };
        glLightfv(GL_LIGHT0, GL_POSITION, light_pos);
        glLightfv(GL_LIGHT0, GL_AMBIENT, light_ambient);
        glLightfv(GL_LIGHT0, GL_DIFFUSE, light_diffuse);
        glLightfv(GL_LIGHT0, GL_SPECULAR, light_specular);
        glDisable(GL_LIGHTING);
        glColor3f(1.0f, 0.9f, 0.7f);
        drawSphere(SUN_RADIUS, 50, 50, NULL, NULL, NULL, 0.0f);
        glEnable(GL_LIGHTING);
        glPopMatrix();
        glPushMatrix();
        drawOrbit(EARTH_ORBIT);
        drawOrbit(MARS_ORBIT);
        glPopMatrix();
        glPushMatrix();
        glTranslatef(earthX, 0.0f, earthZ);
        glRotatef(-simulationTime * EARTH_DAY_SPEED * 180.0f / PI, 0.0f, 1.0f, 0.0f);

        GLfloat e_amb[] = { 0.1f, 0.2f, 0.3f, 1.0f };
        GLfloat e_diff[] = { 0.0f, 0.4f, 0.7f, 1.0f };
        GLfloat e_spec[] = { 0.8f, 0.85f, 0.9f, 1.0f };

        if (solarEclipseActive) {
            e_diff[0] *= 0.2f; e_diff[1] *= 0.2f; e_diff[2] *= 0.2f;
        }

        drawSphere(EARTH_RADIUS, 30, 30, e_amb, e_diff, e_spec, 50.0f);

        glDisable(GL_LIGHTING);
        glColor3f(0.5f, 0.5f, 0.5f);
        drawOrbit(MOON_ORBIT);
        glEnable(GL_LIGHTING);

        glPushMatrix();
        glTranslatef(moonX_rel, 0.0f, moonZ_rel);
        GLfloat m_amb[] = { 0.1f, 0.1f, 0.1f, 1.0f };
        GLfloat m_diff[] = { 0.8f, 0.8f, 0.8f, 1.0f };
        GLfloat m_spec[] = { 0.2f, 0.2f, 0.2f, 1.0f };

        if (lunarEclipseActive) {
            m_diff[0] *= 0.2f; m_diff[1] *= 0.2f; m_diff[2] *= 0.2f;
        }

        drawSphere(MOON_RADIUS, 20, 20, m_amb, m_diff, m_spec, 10.0f);
        glPopMatrix();
        glPopMatrix();
        glPushMatrix();
        glTranslatef(marsX, 0.0f, marsZ);
        GLfloat ma_amb[] = { 0.25f, 0.1f, 0.05f, 1.0f };
        GLfloat ma_diff[] = { 0.85f, 0.35f, 0.15f, 1.0f };
        GLfloat ma_spec[] = { 0.1f, 0.1f, 0.1f, 1.0f };
        drawSphere(MARS_RADIUS, 30, 30, ma_amb, ma_diff, ma_spec, 30.0f);
        glPopMatrix();
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}

void processInput(GLFWwindow* window, float deltaTime)
{
    float cameraSpeed = 10.0f * deltaTime;
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        cameraPos += cameraSpeed * cameraFront;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        cameraPos -= cameraSpeed * cameraFront;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        cameraPos -= glm::normalize(glm::cross(cameraFront, glm::vec3(0.0f, 1.0f, 0.0f))) * cameraSpeed;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        cameraPos += glm::normalize(glm::cross(cameraFront, glm::vec3(0.0f, 1.0f, 0.0f))) * cameraSpeed;

    if (glfwGetKey(window, GLFW_KEY_G) == GLFW_PRESS) {
        solarEclipseActive = true;
        lunarEclipseActive = false;
        freezeMotion = true;
        TimeScale = 0.0f;
    }
    if (glfwGetKey(window, GLFW_KEY_H) == GLFW_PRESS) {
        lunarEclipseActive = true;
        solarEclipseActive = false;
        freezeMotion = true;
        TimeScale = 0.0f;
    }
    if (glfwGetKey(window, GLFW_KEY_J) == GLFW_PRESS) {
        lunarEclipseActive = false;
        solarEclipseActive = false;
        freezeMotion = false;
        TimeScale = 1.0f;
    }
}

void mouse_callback(GLFWwindow* window, double xpos, double ypos)
{
    if (firstMouse) { lastX = xpos; lastY = ypos; firstMouse = false; }
    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos;
    lastX = xpos;
    lastY = ypos;
    float sensitivity = 0.1f;
    xoffset *= sensitivity;
    yoffset *= sensitivity;
    cameraYaw += xoffset;
    cameraPitch += yoffset;
    if (cameraPitch > 89.0f) cameraPitch = 89.0f;
    if (cameraPitch < -89.0f) cameraPitch = -89.0f;
    glm::vec3 front;
    front.x = cos(glm::radians(cameraYaw)) * cos(glm::radians(cameraPitch));
    front.y = sin(glm::radians(cameraPitch));
    front.z = sin(glm::radians(cameraYaw)) * cos(glm::radians(cameraPitch));
    cameraFront = glm::normalize(front);
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}

void drawOrbit(float radius) {
    glDisable(GL_LIGHTING);
    glColor3f(0.5f, 0.5f, 0.5f);
    glLineWidth(1.0f);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < 360; i++) {
        float angle = (float)i * PI / 180.0f;
        glVertex3f(radius * cos(angle), 0.0f, radius * sin(angle));
    }
    glEnd();
    glEnable(GL_LIGHTING);
}

void drawSphere(float radius, int slices, int stacks, const GLfloat* ambient, const GLfloat* diffuse, const GLfloat* specular, float shininess)
{
    if (ambient && diffuse) {
        glMaterialfv(GL_FRONT, GL_AMBIENT, ambient);
        glMaterialfv(GL_FRONT, GL_DIFFUSE, diffuse);
        if (specular) {
            glMaterialfv(GL_FRONT, GL_SPECULAR, specular);
            glMaterialf(GL_FRONT, GL_SHININESS, shininess);
        }
    }
    for (int i = 0; i < stacks; i++) {
        float lat0 = PI * (-0.5f + (float)i / stacks);
        float lat1 = PI * (-0.5f + (float)(i + 1) / stacks);
        float z0 = sin(lat0);
        float z1 = sin(lat1);
        float r0 = cos(lat0);
        float r1 = cos(lat1);
        glBegin(GL_QUAD_STRIP);
        for (int j = 0; j <= slices; j++) {
            float lng = 2 * PI * (float)(j) / slices;
            float x = cos(lng);
            float y = sin(lng);
            glNormal3f(x * r0, y * r0, z0);
            glVertex3f(x * r0 * radius, y * r0 * radius, z0 * radius);
            glNormal3f(x * r1, y * r1, z1);
            glVertex3f(x * r1 * radius, y * r1 * radius, z1 * radius);
        }
        glEnd();
    }
}
