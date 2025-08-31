#include <iostream>
#include <thread>
#include <vector>
#include <mutex>
#include <chrono>
#include <cstring>
#include <unistd.h>
#include <arpa/inet.h>
#include <algorithm>
#include <deque>

// SDL2
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>

std::vector<int> clients;
std::mutex clients_mutex;

std::deque<std::string> messages;   // store chat messages
std::mutex messages_mutex;

// To build: g++ server_sdl.cpp -o chat_server -pthread -lSDL2 -lSDL2_ttf
// Run: ./chat_server

void broadcast(const std::string &msg, int sender_fd) {
    std::lock_guard<std::mutex> lock(clients_mutex);
    for (int fd : clients) {
        if (fd != sender_fd) {
            send(fd, msg.c_str(), msg.size(), 0);
        }
    }
}

void add_message(const std::string &msg) {
    std::lock_guard<std::mutex> lock(messages_mutex);
    messages.push_back(msg);
    if (messages.size() > 50) { // keep only recent 50 messages
        messages.pop_front();
    }
}

void handle_client(int client_fd) {
    auto start = std::chrono::steady_clock::now();

    char buffer[1024];
    while (true) {
        auto now = std::chrono::steady_clock::now();
        if (std::chrono::duration_cast<std::chrono::minutes>(now - start).count() >= 30) {
            add_message("Client " + std::to_string(client_fd) + " timed out after 30 minutes");
            break;
        }

        int bytes = recv(client_fd, buffer, sizeof(buffer)-1, MSG_DONTWAIT);
        if (bytes > 0) {
            buffer[bytes] = '\0';
            std::string msg = "Client " + std::to_string(client_fd) + ": " + buffer;
            add_message(msg);
            broadcast(msg, client_fd);
        }
        else if (bytes == 0) {
            break;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    close(client_fd);
    {
        std::lock_guard<std::mutex> lock(clients_mutex);
        clients.erase(std::remove(clients.begin(), clients.end(), client_fd), clients.end());
    }
    add_message("Client " + std::to_string(client_fd) + " disconnected");
}

void render_messages(SDL_Renderer* renderer, TTF_Font* font) {
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);

    std::lock_guard<std::mutex> lock(messages_mutex);

    int y = 10;
    for (const auto &msg : messages) {
        SDL_Color white = {255, 255, 255, 255};
        SDL_Surface* surface = TTF_RenderUTF8_Blended(font, msg.c_str(), white);
        SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surface);

        SDL_Rect dst;
        dst.x = 10;
        dst.y = y;
        dst.w = surface->w;
        dst.h = surface->h;
        SDL_RenderCopy(renderer, texture, nullptr, &dst);

        y += surface->h + 5;

        SDL_FreeSurface(surface);
        SDL_DestroyTexture(texture);
    }

    SDL_RenderPresent(renderer);
}

int main() {
    // Setup server socket
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(9080);

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    bind(server_fd, (sockaddr*)&addr, sizeof(addr));
    listen(server_fd, 10);

    std::thread accept_thread([&]() {
        while (true) {
            int client_fd = accept(server_fd, nullptr, nullptr);
            if (client_fd >= 0) {
                {
                    std::lock_guard<std::mutex> lock(clients_mutex);
                    clients.push_back(client_fd);
                }
                add_message("Client connected: " + std::to_string(client_fd));
                std::thread(handle_client, client_fd).detach();
            }
        }
    });

    // Setup SDL2
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        std::cerr << "SDL could not initialize! SDL_Error: " << SDL_GetError() << "\n";
        return 1;
    }

    if (TTF_Init() < 0) {
        std::cerr << "TTF could not initialize! TTF_Error: " << TTF_GetError() << "\n";
        return 1;
    }

    SDL_Window* window = SDL_CreateWindow("Chat Server Console",
                                          SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                          600, 400, SDL_WINDOW_SHOWN);

    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    TTF_Font* font = TTF_OpenFont("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", 16);

    if (!font) {
        std::cerr << "Failed to load font: " << TTF_GetError() << "\n";
        return 1;
    }

    bool quit = false;
    SDL_Event e;
    while (!quit) {
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) {
                quit = true;
            }
        }
        render_messages(renderer, font);
        SDL_Delay(100);
    }

    // Cleanup
    TTF_CloseFont(font);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    TTF_Quit();
    SDL_Quit();

    close(server_fd);
    accept_thread.detach();
    return 0;
}
