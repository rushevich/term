// ------------ GL Loader ---------
#include <glad/gl.h>
// --------------------------------

// ------------- GL ---------------
#include <GLFW/glfw3.h>
#include <ft2build.h>
#include FT_FREETYPE_H
#include <glm/glm.hpp>
// --------------------------------

// ------------- CXX --------------
#include <map>
#include <optional>
#include <stdexcept>
// --------------------------------

// ------------- C ----------------
#include <cstdio>
#include <fcntl.h>
#include <iostream>
#include <stdlib.h>
#include <sys/select.h>
#include <sys/wait.h>
#include <termios.h>
#include <unistd.h>
#include <util.h>
// --------------------------------

[[maybe_unused]] static constexpr int width { 1200 };
[[maybe_unused]] static constexpr int height { 600 };

using termios_t = termios;
static termios_t original_settings;

namespace rushevich::font {
    /*-------------------------------------------------- */
    /* ----------- FreeType helper functions ----------- */
    /*-------------------------------------------------- */
    using Font = std::pair<FT_Library, FT_Face>;

    // Keep it trivial
    struct FontCharacter {
        unsigned int t_id;    // ID handle of glyph texture
        glm::ivec2 size;      // size of glyph
        glm::ivec2 bearing;   // offset from baseline to left/top of glyph
        unsigned int advance; // horizontal distance to advance to next glyph
    };

    static inline std::map<char, FontCharacter> char_map;
    // Attempts to set up a FreeType font (hard-coded for now)
    // Returns false upon failure
    std::optional<Font> try_init_ft() {
        FT_Library ft_lib;
        FT_Face ft_face;
        if (FT_Init_FreeType(&ft_lib)) {
            FT_Done_FreeType(ft_lib);
            return {};
        }
        std::string_view font_path { "./FiraCodeNerdFontMono-Regular.ttf" };
        if (FT_New_Face(ft_lib, font_path.data(), 0, &ft_face)) {
            FT_Done_Face(ft_face);
            FT_Done_FreeType(ft_lib);
            return {};
        }
        FT_Set_Pixel_Sizes(ft_face, 0, 48); // Pixel height 48, automatically scale width
        return Font { ft_lib, ft_face };
    }

    void populate_char_map(FT_Face& ft_face) {
        glPixelStoref(GL_UNPACK_ALIGNMENT, 1);
        for (unsigned char c { 0 }; c < 128; ++c) {
            if (FT_Load_Char(ft_face, c, FT_LOAD_RENDER)) {
                // throw std::runtime_error(std::format("Failed to load char: {}", c));
                continue;
            }
            unsigned int texture;
            glGenTextures(1, &texture);
            glBindTexture(GL_TEXTURE_2D, texture);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RED, ft_face->glyph->bitmap.width,
                         ft_face->glyph->bitmap.rows, 0, GL_RED, GL_UNSIGNED_BYTE,
                         ft_face->glyph->bitmap.buffer);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            FontCharacter character {
                texture, glm::ivec2(ft_face->glyph->bitmap.width, ft_face->glyph->bitmap.rows),
                glm::ivec2(ft_face->glyph->bitmap_left, ft_face->glyph->bitmap_top),
                static_cast<unsigned int>(ft_face->glyph->advance.x)
            };
            char_map.insert({ c, character });
        }
        glBindTexture(GL_TEXTURE_2D, 0);
    }

    auto get_char_graphics() {
        auto font = try_init_ft();
        if (!font) {
            throw std::runtime_error("Failed to initialize FreeType");
        }
        auto [lib, face] { font.value() };
        populate_char_map(face);
        FT_Done_Face(face);
        FT_Done_FreeType(lib);
        return char_map;
    }
} // namespace rushevich::font
/*-------------------------------------------------- */
/*-------------------------------------------------- */
/*-------------------------------------------------- */

int spawn_pty_shell(int& out_master_fd) {
    int master_fd {};

    pid_t pid { forkpty(&master_fd, nullptr, nullptr, nullptr) };
    if (pid < 0) {
        perror("forkpty");
        return -1;
    }

    if (!pid) {
        setenv("TERM", "xterm-256color", 1);
        const char* shell = getenv("SHELL");
        if (!shell)
            shell = "/bin/sh";
        execlp(shell, shell, nullptr);
        perror("execlp"); // only reached on failure
        _exit(127);
        // throw std::runtime_error("Shell execution failed");
    }

    out_master_fd = master_fd;
    return pid;
}

void enable_raw_mode(int fd) {
    tcgetattr(fd, &original_settings);
    termios_t raw_mode = original_settings;
    raw_mode.c_lflag &= ~(
        ECHO | ICANON); // Disables canonical mode and echoing so we see only one set of our input

    tcsetattr(fd, TCSAFLUSH, &raw_mode);
}

static void key_callback(GLFWwindow* window, int key, [[maybe_unused]] int scancode, int action,
                         [[maybe_unused]] int mods) {
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    }
}

static void error_callback([[maybe_unused]] int error, const char* desc) {
    std::cerr << "Error: " << desc << '\n';
}

int main() {
    // Window boilerplate code
    glfwSetErrorCallback(error_callback);
    if (!glfwInit()) {
        return 1;
    }
    GLFWwindow* term_window { glfwCreateWindow(640, 480, "Term", nullptr, nullptr) };
    if (!term_window) {
        std::cerr << "failed to create glfw window\n";
        glfwDestroyWindow(term_window);
    }
    glfwSetKeyCallback(term_window, key_callback);
    glfwMakeContextCurrent(term_window);

    if (!gladLoadGL(glfwGetProcAddress)) {
        std::cout << "failed to init glad\n";
        return -1;
    }
    glEnable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    //
    // Pty boiler plate code -------------
    int master_fd {};
    pid_t child { spawn_pty_shell(master_fd) };
    if (child < 0)
        return 1;

    enable_raw_mode(STDIN_FILENO);

    char buf[4096];
    // Pty boiler plate code -------------
    //

    glfwSwapInterval(1);
    while (!glfwWindowShouldClose(term_window)) {
        fd_set rfd;
        FD_ZERO(&rfd); // we prepar a file descriptor set that we can pass to select
        FD_SET(STDIN_FILENO, &rfd);
        FD_SET(master_fd, &rfd);
        if (select(master_fd + 1, &rfd, nullptr, nullptr, nullptr) < 0)
            break; // if there is an error

        if (FD_ISSET(master_fd, &rfd)) { // If the terminal is ready for reads we read
            ssize_t n = read(master_fd, buf, sizeof buf);
            if (n <= 0)
                break;
            buf[n] = '\0';
            write(STDOUT_FILENO, buf, n);
        }
        if (FD_ISSET(
                STDIN_FILENO,
                &rfd)) { // If the process' (soon to be term em) stdin is prepared to read, we read
            ssize_t n = read(STDIN_FILENO, buf, sizeof buf);
            if (n <= 0)
                break;
            buf[n] = '\0';
            write(master_fd, buf, n);
        }
        glfwPollEvents();
        glfwSwapBuffers(term_window);
    }
    glfwDestroyWindow(term_window);
    glfwTerminate();
    int status {};
    waitpid(child, &status, 0);
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &original_settings);
    return 0;
}
