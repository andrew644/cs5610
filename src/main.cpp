
// This has to be included first
// clang-format off
#include <lib/glad/include/glad/glad.h>
// clang-format on
#include <GLFW/glfw3.h>
#include <assimp/cimport.h>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <cmath>
#include <fstream>
#include <iostream>
#include <sstream>
#include <vector>

// --- Global State ---
int window_width = 1024;
int window_height = 768;
float zoom_distance = 24.0f;
float yaw = 0.0f;
float pitch = -1.0f;
bool right_mouse_down = false;
bool left_mouse_down = false;
double last_mouse_x = 0.0;
double last_mouse_y = 0.0;

// --- Shader Utilities ---
GLuint compile_shader(GLenum type, const std::string& src) {
	GLuint shader = glCreateShader(type);
	const char* csrc = src.c_str();
	glShaderSource(shader, 1, &csrc, nullptr);
	glCompileShader(shader);

	GLint success = 0;
	glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
	if (!success) {
		char info[512];
		glGetShaderInfoLog(shader, 512, nullptr, info);
		std::cerr << "Shader compile error: " << info << "\n";
		return 0;
	}
	return shader;
}

GLuint create_shader_program(const std::string& vertex_src,
	const std::string& fragment_src) {
	GLuint vs = compile_shader(GL_VERTEX_SHADER, vertex_src);
	GLuint fs = compile_shader(GL_FRAGMENT_SHADER, fragment_src);
	GLuint program = glCreateProgram();
	glAttachShader(program, vs);
	glAttachShader(program, fs);
	glLinkProgram(program);
	glDeleteShader(vs);
	glDeleteShader(fs);
	return program;
}

std::string load_file(const char* path) {
	std::ifstream file(path);
	std::stringstream buffer;
	buffer << file.rdbuf();
	return buffer.str();
}

// --- Callbacks ---
void framebuffer_size_callback(GLFWwindow*, int width, int height) {
	window_width = width;
	window_height = height;
	glViewport(0, 0, width, height);
}

void mouse_button_callback(GLFWwindow* window, int button, int action, int) {
	if (button == GLFW_MOUSE_BUTTON_RIGHT) {
		if (action == GLFW_PRESS) {
			right_mouse_down = true;
			glfwGetCursorPos(window, &last_mouse_x, &last_mouse_y);
		} else if (action == GLFW_RELEASE) {
			right_mouse_down = false;
		}
	}
	if (button == GLFW_MOUSE_BUTTON_LEFT) {
		if (action == GLFW_PRESS) {
			left_mouse_down = true;
			glfwGetCursorPos(window, &last_mouse_x, &last_mouse_y);
		} else if (action == GLFW_RELEASE) {
			left_mouse_down = false;
		}
	}
}

void cursor_pos_callback(GLFWwindow*, double xpos, double ypos) {
	double dx = xpos - last_mouse_x;
	double dy = ypos - last_mouse_y;

	if (right_mouse_down) {
		zoom_distance += dy * 0.01f;
		last_mouse_x = xpos;
		last_mouse_y = ypos;
	}

	if (left_mouse_down) {
		yaw += dx * 0.01f;
		pitch += dy * 0.01f;
		last_mouse_x = xpos;
		last_mouse_y = ypos;
	}
}

// --- Main ---
int main() {
	if (!glfwInit()) {
		std::cerr << "GLFW initialization failed.\n";
		return 1;
	}

	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
	GLFWwindow* window = glfwCreateWindow(window_width, window_height, "CS5610", nullptr, nullptr);
	if (!window) {
		std::cerr << "Failed to create GLFW window.\n";
		glfwTerminate();
		return 1;
	}

	glfwMakeContextCurrent(window);
	glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
	glfwSetMouseButtonCallback(window, mouse_button_callback);
	glfwSetCursorPosCallback(window, cursor_pos_callback);

	if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
		std::cerr << "GLAD init failed.\n";
		return 1;
	}

	const aiScene* scene = aiImportFile(
		"assets/teapot.obj", aiProcessPreset_TargetRealtime_MaxQuality);
	if (!scene || !scene->HasMeshes()) {
		std::cerr << "Failed to load teapot.obj: " << aiGetErrorString() << "\n";
		return 1;
	}
	const aiMesh* mesh = scene->mMeshes[0];
	int num_vertices = mesh->mNumVertices;

	std::vector<float> vertices;
	vertices.reserve(num_vertices * 3);
	for (unsigned int i = 0; i < mesh->mNumVertices; ++i) {
		vertices.push_back(mesh->mVertices[i].x);
		vertices.push_back(mesh->mVertices[i].y);
		vertices.push_back(mesh->mVertices[i].z);
	}

	GLuint vao, vbo;
	glGenVertexArrays(1, &vao);
	glBindVertexArray(vao);
	glGenBuffers(1, &vbo);
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glBufferData(GL_ARRAY_BUFFER, sizeof(float) * vertices.size(),
		vertices.data(), GL_STATIC_DRAW);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), nullptr);
	glEnableVertexAttribArray(0);

	std::string vertex_src = R"(
        #version 330 core
        layout (location = 0) in vec3 aPos;
        uniform mat4 uProjection;
        uniform mat4 uView;
        uniform mat4 uModel;
        void main() {
            gl_Position = uProjection * uView * uModel * vec4(aPos, 1.0);
            gl_PointSize = 10.0;
        }
    )";

	std::string fragment_src = R"(
        #version 330 core
        out vec4 FragColor;
        void main() {
            FragColor = vec4(1.0, 1.0, 1.0, 1.0);
        }
    )";

	GLuint shader = create_shader_program(vertex_src, fragment_src);
	GLint proj_loc = glGetUniformLocation(shader, "uProjection");
	GLint view_loc = glGetUniformLocation(shader, "uView");
	GLint model_loc = glGetUniformLocation(shader, "uModel");

	float model[16] = {
		1,
		0,
		0,
		0,
		0,
		1,
		0,
		0,
		0,
		0,
		1,
		0,
		0,
		0,
		0,
		1,
	};

	while (!glfwWindowShouldClose(window)) {
		if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
			glfwSetWindowShouldClose(window, true);

		float ar = (float)window_width / (float)window_height;
		float fov = 90.0f * M_PI / 180.0f;
		float near = 1.0f, far = 100.0f;
		float z_range = near - far;
		float tan_half_fov = tanf(fov / 2.0f);

		float proj[16] = { 1.0f / (ar * tan_half_fov),
			0,
			0,
			0,
			0,
			1.0f / tan_half_fov,
			0,
			0,
			0,
			0,
			(far + near) / z_range,
			-1.0f,
			0,
			0,
			(2 * far * near) / z_range,
			0 };

		float cy = cosf(-yaw);
		float sy = sinf(-yaw);
		float cp = cosf(-pitch);
		float sp = sinf(-pitch);
		float view[16] = { cy, sp * sy, cp * sy, 0.0f, 0.0f,
			cp, -sp, 0.0f, -sy, sp * cy,
			cp * cy, 0.0f, 0.0f, 0.0f, -zoom_distance,
			1.0f };

		glClearColor(0.1, 0.1, 0.1, 1.0);
		glClear(GL_COLOR_BUFFER_BIT);

		glUseProgram(shader);
		glUniformMatrix4fv(model_loc, 1, GL_FALSE, model);
		glUniformMatrix4fv(view_loc, 1, GL_FALSE, view);
		glUniformMatrix4fv(proj_loc, 1, GL_FALSE, proj);

		glBindVertexArray(vao);
		glDrawArrays(GL_POINTS, 0, num_vertices);

		glfwSwapBuffers(window);
		glfwPollEvents();
	}

	aiReleaseImport(scene);
	glfwDestroyWindow(window);
	glfwTerminate();
	return 0;
}
