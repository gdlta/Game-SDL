#include <SDL.h>
#include <exception>
#include <iostream>
#include <string>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <cmath>
#include <SDL_ttf.h>

using namespace std;

const int SCREEN_WIDTH = 600;
const int SCREEN_HEIGHT = 600;
const int TILE_SIZE = 50;

double calculateAngle(int x1, int y1, int x2, int y2) noexcept {
	double deltaX = x2 - x1;
	double deltaY = y2 - y1;
	double angle = atan2(deltaY, deltaX);
	return angle;
}

bool isWall(int x, int y, int width, int height, int tileset[12][12]) {
	int x1 = x / TILE_SIZE;
	int y1 = y / TILE_SIZE;
	int x2 = (x + width - 1) / TILE_SIZE;
	int y2 = (y + height - 1) / TILE_SIZE;

	return tileset[y1][x1] == 1 || tileset[y1][x1] == -1 ||
		tileset[y1][x2] == 1 || tileset[y1][x2] == -1 ||
		tileset[y2][x1] == 1 || tileset[y2][x1] == -1 ||
		tileset[y2][x2] == 1 || tileset[y2][x2] == -1;
}

bool isWindow(int x, int y, int width, int height, int tileset[12][12]) {
	int x1 = x / TILE_SIZE;
	int y1 = y / TILE_SIZE;
	int x2 = (x + width - 1) / TILE_SIZE;
	int y2 = (y + height - 1) / TILE_SIZE;

	return tileset[y1][x1] == 1 ||
		tileset[y1][x2] == 1 ||
		tileset[y2][x1] == 1 ||
		tileset[y2][x2] == 1;
}

void getPositionTargetBull(int& x, int& y, int tileset[12][12]) {
	int tx, ty;
	do {
		tx = rand() % 12;
		ty = rand() % 12;
	} while ( tileset[ty][tx] != 0 );
	x = tx * TILE_SIZE;
	y = ty * TILE_SIZE;
}


class InitError : public exception {
	string msg;
public:
	InitError();
	InitError(const string&);
	virtual ~InitError() throw();
	virtual const char* what() const throw();
};

InitError::InitError() : exception(), msg(SDL_GetError()) {}

InitError::InitError(const string& m) : exception(), msg(m) {}

InitError::~InitError() throw() {}

const char* InitError::what() const throw() {
	return msg.c_str();
}

class SDL {
	SDL_Window* m_window;
public:
	SDL_Renderer* m_renderer;
	SDL(Uint32 flags = 0);
	virtual ~SDL();
};

SDL::SDL(Uint32 flags) {
	if ( SDL_Init(flags) != 0 )
		throw InitError();
	if ( SDL_CreateWindowAndRenderer(SCREEN_WIDTH, SCREEN_HEIGHT, SDL_WINDOW_SHOWN, &m_window, &m_renderer) != 0 )
		throw InitError();
}

SDL::~SDL() {
	SDL_DestroyWindow(m_window);
	SDL_DestroyRenderer(m_renderer);
	SDL_Quit();
}

int main(int argc, char* argv[]) {
	srand(static_cast<unsigned int>(time(0)));

	SDL sdl(SDL_INIT_VIDEO | SDL_INIT_TIMER);

	SDL_Surface* my_s = SDL_LoadBMP("Texture/player.bmp");
	SDL_Texture* my_tech = SDL_CreateTextureFromSurface(sdl.m_renderer, my_s);
	SDL_Surface* my_bull = SDL_LoadBMP("Texture/new_bullet.bmp");
	SDL_Texture* my_tech_bull = SDL_CreateTextureFromSurface(sdl.m_renderer, my_bull);
	SDL_Surface* my_target_surface = SDL_LoadBMP("Texture/target.bmp");
	SDL_Texture* my_target_texture = SDL_CreateTextureFromSurface(sdl.m_renderer, my_target_surface);

	SDL_Surface* surface_grass = SDL_LoadBMP("Texture/grass.bmp");
	SDL_Texture* tex_grass = SDL_CreateTextureFromSurface(sdl.m_renderer, surface_grass);
	SDL_Surface* surface_wall = SDL_LoadBMP("Texture/wall.bmp");
	SDL_Texture* tex_wall = SDL_CreateTextureFromSurface(sdl.m_renderer, surface_wall);
	SDL_Surface* surface_window = SDL_LoadBMP("Texture/window.bmp");
	SDL_Texture* tex_window = SDL_CreateTextureFromSurface(sdl.m_renderer, surface_window);
	SDL_Surface* surface_bonus = SDL_LoadBMP("Texture/bonus.bmp");
	SDL_Texture* tex_bonus = SDL_CreateTextureFromSurface(sdl.m_renderer, surface_bonus);

	int x = 0, y = 0;
	int target_x = 300, target_y = 200;
	bool target_hit = false;
	int mouse_x = 0, mouse_y = 0;
	double angle = 0;
	int score = 0;
	double bullet_speed = 0.20;
	int max_bulls = 5;

	SDL_Event event;
	bool run = true;
	bool run_bull = false;

	// бонус
	int bonus_x = rand() % (SCREEN_WIDTH - 10);
	int bonus_y = rand() % (SCREEN_HEIGHT - 10);

	Uint32 lastTeleportTime = SDL_GetTicks();
	Uint32 bonus_timer = SDL_GetTicks();
	Uint32 bonus_active_timer = 0;
	bool bonus_show = true;
	bool bonus_active = false;

	// массив пуль 
	vector<double> all_x;
	vector<double> all_y;
	vector<double> angle_bulls;


	SDL_Color textColor = { 0, 0, 125, 255 }; 
	SDL_Color windowColor = { 135, 206, 235, 150 }; 
	SDL_Color wallColor = { 160, 82, 45 , 255 }; 


	if ( TTF_Init() == -1 ) {
		cerr << "TTF_Init error: " << TTF_GetError() << endl;
		return 1;
	}
	TTF_Font* font = TTF_OpenFont("Texture/font.ttf", 40);
	if ( !font ) {
		cerr << "Failed to load font: " << TTF_GetError() << endl;
		return 1;
	}
	SDL_Surface* textSurface = TTF_RenderText_Solid(font, "Score: 0", textColor);
	SDL_Texture* textTexture = SDL_CreateTextureFromSurface(sdl.m_renderer, textSurface);

	int tileset[12][12] = {
	{ 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	{ 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	{ 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	{ 0, 0, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0 },
	{ 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0 },
	{ 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0 },
	{ 0, 0, 0, 0, 1, 1, -1, 1, 1, 1, 0, 0 },
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }
	};

	while ( run ) {
		Uint32 currentTime = SDL_GetTicks();
		while ( SDL_PollEvent(&event) ) {
			if ( event.type == SDL_QUIT ) {
				run = false;
			}
			if ( event.type == SDL_KEYDOWN ) {
				switch ( event.key.keysym.sym ) {
					// игрок
					case SDLK_UP:
						if ( !isWall(x, y - 10, 50, 50, tileset) ) {
							y -= 10;
						}
						break;
					case SDLK_DOWN:
						if ( !isWall(x, y + 10, 50, 50, tileset) ) {
							y += 10;
						}
						break;
					case SDLK_LEFT:
						if ( !isWall(x - 10, y, 50, 50, tileset) ) {
							x -= 10;
						}
						break;
					case SDLK_RIGHT:
						if ( !isWall(x + 10, y, 50, 50, tileset) ) {
							x += 10;
						}
						break;
						// цель
					case SDLK_w:
						if ( !isWall(target_x, target_y - 10, 50, 50, tileset) ) {
							target_y -= 10;
						}
						break;
					case SDLK_s:
						if ( !isWall(target_x, target_y + 10, 50, 50, tileset) ) {
							target_y += 10;
						}
						break;
					case SDLK_a:
						if ( !isWall(target_x - 10, target_y, 50, 50, tileset) ) {
							target_x -= 10;
						}
						break;
					case SDLK_d:
						if ( !isWall(target_x + 10, target_y, 50, 50, tileset) ) {
							target_x += 10;
						}

						break;
					case SDLK_q:
						run = false;
						break;
				}
			}


			else if ( event.type == SDL_MOUSEMOTION ) {
				mouse_x = event.motion.x;
				mouse_y = event.motion.y;
				angle = calculateAngle(x + 25, y + 25, mouse_x, mouse_y);
			}


			else if ( event.type == SDL_MOUSEBUTTONDOWN ) {

				if ( all_x.size() < max_bulls ) {
					angle_bulls.push_back(angle);
					all_x.push_back(x + 25);
					all_y.push_back(y + 25);
				}
			}
		}

		Uint32 now = SDL_GetTicks();

		//обновление бонуса
		if ( now - bonus_timer > 3000 ) {
			getPositionTargetBull(bonus_x, bonus_y, tileset);

			bonus_timer = now;
		}

		//коллизия бонуса
		if ( x < bonus_x + 10 && x + 50 > bonus_x &&
			y < bonus_y + 10 && y + 50 > bonus_y ) {
			bonus_active = true;
			bonus_active_timer = now;
			bullet_speed = 0.5;
			score += 2;
			
			SDL_FreeSurface(textSurface);
			SDL_DestroyTexture(textTexture);
			string scoreText = "Score: " + to_string(score);
			textSurface = TTF_RenderText_Solid(font, scoreText.c_str(), textColor);
			textTexture = SDL_CreateTextureFromSurface(sdl.m_renderer, textSurface);

			bonus_x = rand() % (SCREEN_WIDTH - 10);
			bonus_y = rand() % (SCREEN_HEIGHT - 10);
			bonus_timer = now;
		}

		//сброс бонуса
		if ( bonus_active && now - bonus_active_timer > 10000 ) {
			bonus_active = false;
			bullet_speed = 0.25;
			bonus_show = true;
			bonus_x = rand() % (SCREEN_WIDTH - 10);
			bonus_y = rand() % (SCREEN_HEIGHT - 10);
			bonus_timer = now;
		}

		x = max(0, min(SCREEN_WIDTH - 50, x));
		y = max(0, min(SCREEN_HEIGHT - 50, y));
		target_x = max(0, min(SCREEN_WIDTH - 50, target_x));
		target_y = max(0, min(SCREEN_HEIGHT - 50, target_y));

		if ( !all_x.empty() ) {
			for ( size_t i = 0; i < all_x.size(); i++ ) {
				all_x[i] += bullet_speed * cos(angle_bulls[i]);
				all_y[i] += bullet_speed * sin(angle_bulls[i]);

				if ( isWindow(all_x[i] - 10, all_y[i] - 10, 20, 20, tileset) ) {
					int tileX = (all_x[i]) / TILE_SIZE;
					int tileY = (all_y[i]) / TILE_SIZE;

					if ( tileset[tileY][tileX] == 1 ) {
						if ( abs(all_x[i] - tileX * TILE_SIZE) < 5 && abs(all_y[i] - tileY * TILE_SIZE) < 5 ) {
							all_x[i] -= bullet_speed * cos(angle_bulls[i]);
							all_y[i] -= bullet_speed * sin(angle_bulls[i]);
						}
						angle_bulls[i] = -angle_bulls[i];
					}
					else {
						angle_bulls[i] = M_PI - angle_bulls[i];
					}
				}

				if ( all_x[i]  < 10 || all_x[i] > SCREEN_WIDTH - 10 ) {
					angle_bulls[i] = M_PI - angle_bulls[i];
				}
				if ( all_y[i] < 10 || all_y[i] > SCREEN_HEIGHT - 10 ) {
					angle_bulls[i] = -angle_bulls[i];
				}
			}


			// коллизия пуль и цели
			for ( int i = all_x.size() - 1; i >= 0; --i ) {
				if ( all_x[i] > target_x && all_x[i] < target_x + 50 &&
					all_y[i] > target_y && all_y[i] < target_y + 50 ) {
					target_hit = true;
					score++;
					SDL_FreeSurface(textSurface);
					SDL_DestroyTexture(textTexture);

					string scoreText = "Score: " + to_string(score);
					textSurface = TTF_RenderText_Solid(font, scoreText.c_str(), textColor);
					textTexture = SDL_CreateTextureFromSurface(sdl.m_renderer, textSurface);

					all_x.erase(all_x.begin() + i);
					all_y.erase(all_y.begin() + i);
					angle_bulls.erase(angle_bulls.begin() + i);
				}
			}

			if ( target_hit ) {
				getPositionTargetBull(target_x, target_y, tileset);
				target_hit = false;
			}
			run_bull = true;
		}

		SDL_SetRenderDrawColor(sdl.m_renderer, 0, 0, 0, 255);
		SDL_RenderClear(sdl.m_renderer);




		
		/*for ( int i = 0; i < 12; ++i ) {
			for ( int j = 0; j < 12; ++j ) {
				SDL_Rect tileRect = { j * TILE_SIZE, i * TILE_SIZE, TILE_SIZE, TILE_SIZE };

				if ( tileset[i][j] == 1 ) {
					SDL_SetRenderDrawColor(sdl.m_renderer, wallColor.r, wallColor.g, wallColor.b, wallColor.a);
					SDL_RenderFillRect(sdl.m_renderer, &tileRect);
				}
				else if ( tileset[i][j] == -1 ) {
					SDL_SetRenderDrawColor(sdl.m_renderer, windowColor.r, windowColor.g, windowColor.b, windowColor.a);
					SDL_RenderFillRect(sdl.m_renderer, &tileRect);
				}
			}
		}*/

		// таилсет (фон)
		SDL_SetRenderDrawBlendMode(sdl.m_renderer, SDL_BLENDMODE_BLEND);
		for ( int i = 0; i < 12; ++i ) {
			for ( int j = 0; j < 12; ++j ) {
				SDL_Rect tileRect = { j * TILE_SIZE, i * TILE_SIZE, TILE_SIZE, TILE_SIZE };
				SDL_RenderCopy(sdl.m_renderer, tex_grass, NULL, &tileRect); 
				
			}
		}
		

		SDL_Rect target_rect = { target_x, target_y, 50, 50 };
		SDL_RenderCopyEx(sdl.m_renderer, my_target_texture, NULL, &target_rect, 0, NULL, SDL_FLIP_NONE);

		SDL_SetRenderDrawColor(sdl.m_renderer, 255, 255, 0, 255);

		SDL_Rect bonus_rect = { bonus_x, bonus_y, 10, 10 };
		SDL_RenderCopyEx(sdl.m_renderer, tex_bonus, NULL, &bonus_rect, 0, NULL, SDL_FLIP_NONE);

		
		if ( run_bull ) {
			for ( size_t i = 0; i < all_x.size(); ++i ) {
				SDL_Rect bullet_rect = { (int)all_x[i] - 10, (int)all_y[i] - 10, 20, 20 };
				SDL_RenderCopyEx(sdl.m_renderer, my_tech_bull, NULL, &bullet_rect, angle_bulls[i] * 180.0 / M_PI, NULL, SDL_FLIP_NONE);
			}
		}
		// версия с окнами поверх пуль
		for ( int i = 0; i < 12; ++i ) {
			for ( int j = 0; j < 12; ++j ) {
				SDL_Rect tileRect = { j * TILE_SIZE, i * TILE_SIZE, TILE_SIZE, TILE_SIZE };
				if ( tileset[i][j] == -1 ) {
					SDL_RenderCopy(sdl.m_renderer, tex_window, NULL, &tileRect);
				}
				if ( tileset[i][j] == 1 ) {
					SDL_RenderCopy(sdl.m_renderer, tex_wall, NULL, &tileRect);

				}
			}
		}
		SDL_Rect player_rect = { x, y, 50, 50 };
		SDL_RenderCopyEx(sdl.m_renderer, my_tech, NULL, &player_rect, angle * 180.0 / M_PI, NULL, SDL_FLIP_NONE);

		SDL_Rect textRect = { 10, 10, textSurface->w, textSurface->h };
		SDL_RenderCopy(sdl.m_renderer, textTexture, NULL, &textRect);
		SDL_RenderPresent(sdl.m_renderer);
	}
	SDL_FreeSurface(my_s);
	SDL_FreeSurface(my_bull);
	SDL_FreeSurface(my_target_surface);
	SDL_FreeSurface(surface_wall);
	SDL_FreeSurface(surface_window);
	SDL_FreeSurface(surface_bonus);
	SDL_FreeSurface(textSurface);
	SDL_DestroyTexture(my_tech);
	SDL_DestroyTexture(my_tech_bull);
	SDL_DestroyTexture(my_target_texture);
	SDL_DestroyTexture(tex_wall);
	SDL_DestroyTexture(tex_window);
	SDL_DestroyTexture(tex_bonus);
	SDL_DestroyTexture(tex_grass);
	SDL_DestroyTexture(textTexture);

	TTF_CloseFont(font);
	TTF_Quit();
	SDL_Quit();


	return 0;
}
