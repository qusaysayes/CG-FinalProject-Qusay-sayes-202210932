// ==================== المكتبات ====================
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <windows.h>
// ==================== إعدادات النافذة ====================
const unsigned int SCR_WIDTH = 1280;
const unsigned int SCR_HEIGHT = 720;

// ==================== إعدادات الكاميرا واللاعب ====================
float playerX = 0.0f, playerY = 0.5f, playerZ = 0.0f;
float playerAngle = 0.0f;
float playerSpeed = 8.0f;
float turnSpeed = 90.0f;
// --- متغيرات الماوس الجديدة ---
float lastX = 640.0f; // نص عرض الشاشة تقريباً
float lastY = 360.0f; // نص طول الشاشة تقريباً
bool firstMouse = true;
    

// قفز
bool isJumping = false;
float jumpVelocity = 0.0f;
const float JUMP_INITIAL_VELOCITY = 8.0f;
const float GRAVITY = 20.0f;

// كاميرا (منظور ثالث)
float camDistance = 6.0f;
float camHeight = 2.0f;
float cameraYaw = 0.0f;
float cameraPitch = 20.0f;

// ==================== إعدادات العالم ====================
const float PATH_HALF_WIDTH = 5.0f;
const float PATH_LENGTH = 200.0f;
bool reachedGoal = false;

// ==================== العملات ====================
const int NUM_COINS = 5;
struct Coin {
    float x, y, z;
    bool collected;
    float rotation;
};
Coin coins[NUM_COINS];
int coinsCollected = 0;

// ==================== الفخاخ ====================
enum TrapType { TRAP_SAW_H, TRAP_ARROW_V, TRAP_FIST, TRAP_PENDULUM };
struct Trap {
    TrapType type;
    float baseX, baseY, baseZ;
    float x, y, z;
    float sx, sy, sz;
    float param;
};
const int NUM_TRAPS = 4;
Trap traps[NUM_TRAPS];

// ==================== بيانات الرسم (VAO/VBO لكل كائن) ====================
unsigned int cubeVAO, cubeVBO;
unsigned int coinVAO, coinVBO;
unsigned int trapVAO, trapVBO;
unsigned int shaderProgram;

// مصفوفات
glm::mat4 projection;
glm::mat4 view;

// ==================== دالة تحميل Shaders ====================
const char* vertexShaderSource = "#version 330 core\n"
"layout (location = 0) in vec3 aPos;\n"
"layout (location = 1) in vec3 aColor;\n"
"uniform mat4 model;\n"
"uniform mat4 view;\n"
"uniform mat4 projection;\n"
"out vec3 Color;\n"
"void main() {\n"
"    gl_Position = projection * view * model * vec4(aPos, 1.0);\n"
"    Color = aColor;\n"
"}\n";

// دور على هذا المتغير في بداية الكود (تقريباً سطر 65) واستبدله بالكامل:
const char* fragmentShaderSource = "#version 330 core\n"
"out vec4 FragColor;\n"
"uniform vec3 ourColor;\n"
"void main() {\n"
"    FragColor = vec4(ourColor, 1.0);\n"
"}\n";

unsigned int compileShader(unsigned int type, const char* source) {
    unsigned int shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, NULL);
    glCompileShader(shader);
    int success;
    char infoLog[512];
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(shader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::COMPILATION_FAILED\n" << infoLog << std::endl;
    }
    return shader;
}

void initShaders() {
    unsigned int vertexShader = compileShader(GL_VERTEX_SHADER, vertexShaderSource);
    unsigned int fragmentShader = compileShader(GL_FRAGMENT_SHADER, fragmentShaderSource);
    shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);
    int success;
    char infoLog[512];
    glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
    if (!success) {
        glGetProgramInfoLog(shaderProgram, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::PROGRAM_LINKING_FAILED\n" << infoLog << std::endl;
    }
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
}

// ==================== رؤوس المكعب (36 رأس لـ 12 مثلث) ====================
float cubeVertices[] = {
    // positions          // colors (RGB)
    // الوجه الأمامي
    -0.5f, -0.5f,  0.5f,  1.0f, 1.0f, 1.0f,
     0.5f, -0.5f,  0.5f,  1.0f, 1.0f, 1.0f,
     0.5f,  0.5f,  0.5f,  1.0f, 1.0f, 1.0f,
     0.5f,  0.5f,  0.5f,  1.0f, 1.0f, 1.0f,
    -0.5f,  0.5f,  0.5f,  1.0f, 1.0f, 1.0f,
    -0.5f, -0.5f,  0.5f,  1.0f, 1.0f, 1.0f,
    // الوجه الخلفي
    -0.5f, -0.5f, -0.5f,  1.0f, 1.0f, 1.0f,
     0.5f, -0.5f, -0.5f,  1.0f, 1.0f, 1.0f,
     0.5f,  0.5f, -0.5f,  1.0f, 1.0f, 1.0f,
     0.5f,  0.5f, -0.5f,  1.0f, 1.0f, 1.0f,
    -0.5f,  0.5f, -0.5f,  1.0f, 1.0f, 1.0f,
    -0.5f, -0.5f, -0.5f,  1.0f, 1.0f, 1.0f,
    // الوجه الأيمن
     0.5f, -0.5f, -0.5f,  1.0f, 1.0f, 1.0f,
     0.5f,  0.5f, -0.5f,  1.0f, 1.0f, 1.0f,
     0.5f,  0.5f,  0.5f,  1.0f, 1.0f, 1.0f,
     0.5f,  0.5f,  0.5f,  1.0f, 1.0f, 1.0f,
     0.5f, -0.5f,  0.5f,  1.0f, 1.0f, 1.0f,
     0.5f, -0.5f, -0.5f,  1.0f, 1.0f, 1.0f,
     // الوجه الأيسر
     -0.5f, -0.5f, -0.5f,  1.0f, 1.0f, 1.0f,
     -0.5f,  0.5f, -0.5f,  1.0f, 1.0f, 1.0f,
     -0.5f,  0.5f,  0.5f,  1.0f, 1.0f, 1.0f,
     -0.5f,  0.5f,  0.5f,  1.0f, 1.0f, 1.0f,
     -0.5f, -0.5f,  0.5f,  1.0f, 1.0f, 1.0f,
     -0.5f, -0.5f, -0.5f,  1.0f, 1.0f, 1.0f,
     // الوجه العلوي
     -0.5f,  0.5f, -0.5f,  1.0f, 1.0f, 1.0f,
      0.5f,  0.5f, -0.5f,  1.0f, 1.0f, 1.0f,
      0.5f,  0.5f,  0.5f,  1.0f, 1.0f, 1.0f,
      0.5f,  0.5f,  0.5f,  1.0f, 1.0f, 1.0f,
     -0.5f,  0.5f,  0.5f,  1.0f, 1.0f, 1.0f,
     -0.5f,  0.5f, -0.5f,  1.0f, 1.0f, 1.0f,
     // الوجه السفلي
     -0.5f, -0.5f, -0.5f,  1.0f, 1.0f, 1.0f,
      0.5f, -0.5f, -0.5f,  1.0f, 1.0f, 1.0f,
      0.5f, -0.5f,  0.5f,  1.0f, 1.0f, 1.0f,
      0.5f, -0.5f,  0.5f,  1.0f, 1.0f, 1.0f,
     -0.5f, -0.5f,  0.5f,  1.0f, 1.0f, 1.0f,
     -0.5f, -0.5f, -0.5f,  1.0f, 1.0f, 1.0f
};

// رؤوس العملة (مكعب ذهبي صغير)
float coinVertices[216];  // 36 رأس × 6 قيم (pos 3 + color 3)
void initCoinVertices() {
    for (int i = 0; i < 36; i++) {
        // position (نفس cubeVertices)
        coinVertices[i * 6 + 0] = cubeVertices[i * 6 + 0];
        coinVertices[i * 6 + 1] = cubeVertices[i * 6 + 1];
        coinVertices[i * 6 + 2] = cubeVertices[i * 6 + 2];
        // color (ذهبي)
        coinVertices[i * 6 + 3] = 1.0f;
        coinVertices[i * 6 + 4] = 0.8f;
        coinVertices[i * 6 + 5] = 0.0f;
    }
}

// رؤوس الفخ (أحمر)
float trapVertices[216];
void initTrapVertices() {
    for (int i = 0; i < 36; i++) {
        trapVertices[i * 6 + 0] = cubeVertices[i * 6 + 0];
        trapVertices[i * 6 + 1] = cubeVertices[i * 6 + 1];
        trapVertices[i * 6 + 2] = cubeVertices[i * 6 + 2];
        trapVertices[i * 6 + 3] = 0.8f;
        trapVertices[i * 6 + 4] = 0.0f;
        trapVertices[i * 6 + 5] = 0.0f;
    }
}

// ==================== تهيئة بيانات الرسم ====================
void initBuffers() {
    // مكعب عادي (للأرضية والجدران واللاعب)
    glGenVertexArrays(1, &cubeVAO);
    glGenBuffers(1, &cubeVBO);
    glBindVertexArray(cubeVAO);
    glBindBuffer(GL_ARRAY_BUFFER, cubeVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(cubeVertices), cubeVertices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    // عملات
    initCoinVertices();
    glGenVertexArrays(1, &coinVAO);
    glGenBuffers(1, &coinVBO);
    glBindVertexArray(coinVAO);
    glBindBuffer(GL_ARRAY_BUFFER, coinVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(coinVertices), coinVertices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    // فخاخ
    initTrapVertices();
    glGenVertexArrays(1, &trapVAO);
    glGenBuffers(1, &trapVBO);
    glBindVertexArray(trapVAO);
    glBindBuffer(GL_ARRAY_BUFFER, trapVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(trapVertices), trapVertices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
}

// ==================== تهيئة الفخاخ ====================
void initTraps() {
    traps[0] = { TRAP_SAW_H, 0.0f, 0.5f, 30.0f, 0,0,0, 0.8f,0.3f,0.8f, 0.0f };
    traps[1] = { TRAP_ARROW_V, 0.0f, 0.5f, 70.0f, 0,0,0, 0.4f,1.2f,0.4f, 0.0f };
    traps[2] = { TRAP_FIST, 4.0f, 0.5f, 110.0f, 0,0,0, 0.8f,0.8f,1.2f, 0.0f };
    traps[3] = { TRAP_PENDULUM, 0.0f, 3.0f, 150.0f, 0,0,0, 0.4f,2.0f,0.4f, 0.0f };
}

// ==================== تهيئة العملات ====================
void initCoins() {
    float coinPositions[NUM_COINS][3] = {
        {0.0f, 0.5f, 15.0f},
        {2.5f, 0.5f, 45.0f},
        {-2.5f, 0.5f, 80.0f},
        {1.5f, 0.7f, 120.0f},
        {-1.5f, 0.7f, 170.0f}
    };
    for (int i = 0; i < NUM_COINS; i++) {
        coins[i].x = coinPositions[i][0];
        coins[i].y = coinPositions[i][1];
        coins[i].z = coinPositions[i][2];
        coins[i].collected = false;
        coins[i].rotation = 0.0f;
    }
}

// ==================== تحديث الفخاخ ====================
void updateTraps(float dt) {
    for (int i = 0; i < NUM_TRAPS; i++) {
        traps[i].param += dt;
        switch (traps[i].type) {
        case TRAP_SAW_H:
            traps[i].x = traps[i].baseX + sinf(traps[i].param * 2.0f) * 3.0f;
            traps[i].y = traps[i].baseY;
            traps[i].z = traps[i].baseZ;
            break;
        case TRAP_ARROW_V:
            traps[i].x = traps[i].baseX;
            traps[i].y = traps[i].baseY + fabsf(sinf(traps[i].param * 3.0f)) * 2.5f;
            traps[i].z = traps[i].baseZ;
            break;
        case TRAP_FIST:
            traps[i].x = traps[i].baseX - (sinf(traps[i].param * 2.0f) * 0.5f + 0.5f) * 3.0f;
            traps[i].y = traps[i].baseY;
            traps[i].z = traps[i].baseZ;
            break;
        case TRAP_PENDULUM:
            traps[i].x = traps[i].baseX;
            traps[i].y = traps[i].baseY;
            traps[i].z = traps[i].baseZ;
            break;
        }
    }
}

// ==================== التصادم (AABB) ====================
bool checkCollision(float ax, float ay, float az, float ahx, float ahy, float ahz,
    float bx, float by, float bz, float bhx, float bhy, float bhz) {
    return (fabs(ax - bx) <= (ahx + bhx) &&
        fabs(ay - by) <= (ahy + bhy) &&
        fabs(az - bz) <= (ahz + bhz));
}

void updateCollisions() {
    // حدود الطريق
    if (playerX > PATH_HALF_WIDTH - 0.5f) playerX = PATH_HALF_WIDTH - 0.5f;
    if (playerX < -PATH_HALF_WIDTH + 0.5f) playerX = -PATH_HALF_WIDTH + 0.5f;
    if (playerZ < 0.0f) playerZ = 0.0f;
    if (playerZ > PATH_LENGTH) {
        reachedGoal = true;
        playerZ = PATH_LENGTH;
    }

    // التصادم مع الفخاخ
    for (int i = 0; i < NUM_TRAPS; i++) {
        if (checkCollision(playerX, playerY + 0.5f, playerZ, 0.5f, 0.5f, 0.5f,
            traps[i].x, traps[i].y, traps[i].z, 0.4f, 0.4f, 0.4f)) {
            // إعادة تعيين اللاعب
            playerX = 0.0f; playerY = 0.5f; playerZ = 0.0f;
            playerAngle = 0.0f;
            isJumping = false;
            jumpVelocity = 0.0f;
            reachedGoal = false;
            coinsCollected = 0;
            for (int j = 0; j < NUM_COINS; j++) coins[j].collected = false;
            break;
        }
    }

    // جمع العملات
    for (int i = 0; i < NUM_COINS; i++) {
        if (!coins[i].collected) {
            if (checkCollision(playerX, playerY + 0.5f, playerZ, 0.5f, 0.5f, 0.5f,
                coins[i].x, coins[i].y, coins[i].z, 0.4f, 0.4f, 0.4f)) {
                coins[i].collected = true;
                coinsCollected++;
            }
        }
    }
}

// ==================== تحديث اللاعب ====================
void updatePlayer(float dt, GLFWwindow* window) {
    if (reachedGoal) return;

    float rad = playerAngle * 3.14159f / 180.0f;

    // الدوران (Q/E)
    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS)
        playerAngle += turnSpeed * dt;
    if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS)
        playerAngle -= turnSpeed * dt;

    // الحركة (WASD)
    float moveX = 0.0f, moveZ = 0.0f;
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) {
        moveX += sinf(rad);
        moveZ += cosf(rad);
    }
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) {
        moveX -= sinf(rad);
        moveZ -= cosf(rad);
    }
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) {
        moveX += cosf(rad);
        moveZ -= sinf(rad);
    }
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) {
        moveX -= cosf(rad);
        moveZ += sinf(rad);
    }

    float len = sqrt(moveX * moveX + moveZ * moveZ);
    if (len > 0.0f) {
        moveX /= len;
        moveZ /= len;
        playerX += moveX * playerSpeed * dt;
        playerZ += moveZ * playerSpeed * dt;
    }

    // القفز
    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS && !isJumping) {
        isJumping = true;
        jumpVelocity = JUMP_INITIAL_VELOCITY;
    }
    if (isJumping) {
        jumpVelocity -= GRAVITY * dt;
        playerY += jumpVelocity * dt;
        if (playerY <= 0.5f) {
            playerY = 0.5f;
            isJumping = false;
            jumpVelocity = 0.0f;
        }
    }

    updateCollisions();
}

// ==================== دوال الرسم ====================
void drawCube(glm::mat4 model, float r, float g, float b) {
    glUseProgram(shaderProgram);

    // نرسل اللون للـ Shader قبل الرسم
    int colorLoc = glGetUniformLocation(shaderProgram, "ourColor");
    glUniform3f(colorLoc, r, g, b);

    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "view"), 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "projection"), 1, GL_FALSE, glm::value_ptr(projection));

    glBindVertexArray(cubeVAO);
    glDrawArrays(GL_TRIANGLES, 0, 36);
}

void drawScene() {
    // الأرضية (رمادي غامق جداً)
    glm::mat4 model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(0.0f, -0.2f, PATH_LENGTH / 2.0f));
    model = glm::scale(model, glm::vec3(PATH_HALF_WIDTH * 2.0f, 0.2f, PATH_LENGTH));
    drawCube(model, 0.1f, 0.1f, 0.1f); // أسود/رمادي غامق

    // الجدار اليمين (رمادي فاتح عشان يظهر)
    model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(PATH_HALF_WIDTH, 1.5f, PATH_LENGTH / 2.0f));
    model = glm::scale(model, glm::vec3(0.2f, 3.0f, PATH_LENGTH));
    drawCube(model, 0.3f, 0.3f, 0.3f);

    // الجدار اليسار
    model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(-PATH_HALF_WIDTH, 1.5f, PATH_LENGTH / 2.0f));
    model = glm::scale(model, glm::vec3(0.2f, 3.0f, PATH_LENGTH));
    drawCube(model, 0.3f, 0.3f, 0.3f);

    // خط النهاية (أخضر فاقع)
    model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(0.0f, 0.0f, PATH_LENGTH));
    model = glm::scale(model, glm::vec3(PATH_HALF_WIDTH * 2.0f, 0.25f, 2.0f));
    drawCube(model, 0.0f, 1.0f, 0.0f);
}
void drawPlayerModel() {
    // المصفوفة الأساسية لمكان اللاعب ودورانه
    glm::mat4 baseModel = glm::mat4(1.0f);
    baseModel = glm::translate(baseModel, glm::vec3(playerX, playerY, playerZ));
    baseModel = glm::rotate(baseModel, glm::radians(playerAngle), glm::vec3(0.0f, 1.0f, 0.0f));

    // 1. الجسم (أزرق ملكي - Royal Blue)
    glm::mat4 bodyModel = glm::scale(baseModel, glm::vec3(0.6f, 0.6f, 0.6f));
    drawCube(bodyModel, 0.1f, 0.3f, 0.8f);

    // 2. الرأس (أزرق سماوي - Sky Blue) عشان يبين الفرق
    glm::mat4 headPos = glm::translate(baseModel, glm::vec3(0.0f, 0.55f, 0.0f));
    glm::mat4 headModel = glm::scale(headPos, glm::vec3(0.35f, 0.35f, 0.35f));
    drawCube(headModel, 0.4f, 0.7f, 1.0f);

    // 3. العيون (أبيض فاقع)
    // العين اليمين
    glm::mat4 eyeRPos = glm::translate(baseModel, glm::vec3(0.12f, 0.6f, 0.15f));
    glm::mat4 eyeRModel = glm::scale(eyeRPos, glm::vec3(0.08f, 0.08f, 0.08f));
    drawCube(eyeRModel, 1.0f, 1.0f, 1.0f);

    // العين اليسار
    glm::mat4 eyeLPos = glm::translate(baseModel, glm::vec3(-0.12f, 0.6f, 0.15f));
    glm::mat4 eyeLModel = glm::scale(eyeLPos, glm::vec3(0.08f, 0.08f, 0.08f));
    drawCube(eyeLModel, 1.0f, 1.0f, 1.0f);

   
}
void drawCoins() {
    for (int i = 0; i < NUM_COINS; i++) {
        if (coins[i].collected) continue;
        glm::mat4 model = glm::mat4(1.0f);
        model = glm::translate(model, glm::vec3(coins[i].x, coins[i].y, coins[i].z));
        model = glm::rotate(model, glm::radians(coins[i].rotation), glm::vec3(0.0f, 1.0f, 0.0f));
        model = glm::scale(model, glm::vec3(0.4f, 0.3f, 0.4f));
        drawCube(model, 1.0f, 0.8f, 0.0f); // أصفر ذهبي
    }
}

void drawTraps() {
    for (int i = 0; i < NUM_TRAPS; i++) {
        glm::mat4 model = glm::mat4(1.0f);
        model = glm::translate(model, glm::vec3(traps[i].x, traps[i].y, traps[i].z));
        model = glm::scale(model, glm::vec3(traps[i].sx, traps[i].sy, traps[i].sz));
        drawCube(model, 1.0f, 0.0f, 0.0f); // أحمر فاقع
    }
}

// ==================== تحديث الكاميرا ====================
void updateCamera() {
    // حساب الزوايا بالراديان
    float radYaw = glm::radians(cameraYaw);
    float radPitch = glm::radians(cameraPitch);

    // حساب موقع الكاميرا حول اللاعب بناءً على الماوس
    float camX = playerX - cos(radPitch) * sin(radYaw) * camDistance;
    float camZ = playerZ - cos(radPitch) * cos(radYaw) * camDistance;
    float camY = playerY + camHeight + sin(radPitch) * camDistance;

    view = glm::lookAt(glm::vec3(camX, camY, camZ),
        glm::vec3(playerX, playerY + 0.7f, playerZ), // الكاميرا بتطلع ع وجه اللاعب
        glm::vec3(0.0f, 1.0f, 0.0f));
}

// هاي الدالة بتشتغل كل ما حركت الماوس مليمتر واحد
void mouse_callback(GLFWwindow* window, double xposIn, double yposIn) {
    float xpos = (float)xposIn;
    float ypos = (float)yposIn;

    if (firstMouse) {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos; // معكوس عشان المنطق بـ OpenGL
    lastX = xpos;
    lastY = ypos;

    float sensitivity = 0.15f; // سرعة دوران الكاميرا، فيك تغيرها
    xoffset *= sensitivity;
    yoffset *= sensitivity;

    cameraYaw += xoffset;
    cameraPitch += yoffset;

    // عشان الكاميرا ما تقلب شقلبة لما تطلع لفوق كتير
    if (cameraPitch > 89.0f)  cameraPitch = 89.0f;
    if (cameraPitch < -89.0f) cameraPitch = -89.0f;
}

// ==================== main ====================
int main() {
    // تهيئة GLFW
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "3D Game - Modern OpenGL", NULL, NULL);
    if (!window) {
        std::cout << "Failed to create window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetCursorPosCallback(window, mouse_callback); // ربط الماوس بالدالة
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED); // إخفاء الماوس وحبسه جوا اللعبة

    // تهيئة GLAD
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    glEnable(GL_DEPTH_TEST);
    glViewport(0, 0, SCR_WIDTH, SCR_HEIGHT);

    // تهيئة جميع مكونات اللعبة
    initShaders();
    initBuffers();
    initTraps();
    initCoins();

    // إعداد مصفوفة الإسقاط
    projection = glm::perspective(glm::radians(60.0f), (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 500.0f);

    float lastTime = glfwGetTime();

    // الحلقة الرئيسية
    while (!glfwWindowShouldClose(window)) {
        float currentTime = glfwGetTime();
        float dt = currentTime - lastTime;
        lastTime = currentTime;
        if (dt > 0.05f) dt = 0.05f;

        // --- منطق الفوز ---
        if (playerZ >= PATH_LENGTH) {
            // هاد السطر بيطلع الرسالة وبوقف اللعبة مؤقتاً
            MessageBoxA(NULL, "Mabrouk! You Won the Game!", "Victory", MB_OK | MB_ICONINFORMATION);

            // بعد ما يضغط OK، منرجع اللاعب للبداية
            playerZ = 0.0f;
            playerX = 0.0f;

            // إذا عندك عملات، منرجع نخليهم يظهروا (اختياري)
            for (int i = 0; i < NUM_COINS; i++) {
                coins[i].collected = false;
            }
        }
        // ----------------

        updatePlayer(dt, window);
        updateTraps(dt);
        updateCamera();

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glClearColor(0.1f, 0.1f, 0.15f, 1.0f);

        drawScene();
        drawTraps();
        drawCoins();
        drawPlayerModel();

        glfwSwapBuffers(window);
        glfwPollEvents();

        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            glfwSetWindowShouldClose(window, true);
    }

    glfwTerminate();
    return 0;
}