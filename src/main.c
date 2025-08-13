#include "raylib.h"

// for our player
#define GRAVITY 10
#define COLLISION_SIZE 6

// tubes
#define SPAWN_INTERVAL_SECS 1.0
#define TUBE_SPEED -200
#define MAX_TUBES 5
#define GAP_SIZE 200 // vertical gap between top and bottom tubes
#define MIN_TUBE_HEIGHT 100
#define MAX_TUBE_HEIGHT 500

#define MAX_CLOUDS 8
#define CLOUD_SPEED -30
#define MAX_PARTS 4  // up to 4 ellipses per cloud

// death
#define DEATH_TEXT "YOU DIED! PRESS ENTER TO RESTART"

typedef struct Bird {
    Vector2 m_pos;
    float m_vel;
    int m_size;
    Color m_color;
    Rectangle m_collisionRec;
    Texture m_texture;
} Bird;

typedef struct Tube {
    Vector2 m_pos;
    Vector2 m_vsize;
    Rectangle m_collisionRec;
    Color m_color;
} Tube;

typedef struct Cloud {
    Vector2 m_pos;
    Vector2 m_size[MAX_PARTS];
    Vector2 m_offset[MAX_PARTS];
    int m_parts;
    Color m_color;
    float m_speed;
} Cloud;

int DrawBird(Bird *bird);
int UpdateBird(Bird *bird, float frametime);
int DebugDrawCollisionBird(Bird *bird);

int DrawTube(Tube *tube);
int UpdateTube(Tube *tube, float frametime);
void SpawnTubes(Tube *top, Tube *bottom);
void SpawnTubePair(Tube *top, Tube *bottom, float startX);
int RestartGame(Bird *bird, Tube tubesTop[MAX_TUBES], Tube tubesBottom[MAX_TUBES]);
int DebugDrawCollisionTube(Tube *tube);

int SpawnCloud(Cloud *cloud, float startX);
int DrawCloud(Cloud *cloud);
int UpdateCloud(Cloud *cloud, float frametime);

static bool paused = false;
static const int screenWidth = 800, screenHeight = 800;

int main(void) {
    InitWindow(screenWidth, screenHeight, "pasaro");
    SetTargetFPS(60);

    Image car_image = LoadImage("assets/fusca.png");
    if (!IsImageValid(car_image))
        return 0;

    ImageResize(&car_image, 63, 63);

    Texture2D car_texture = LoadTextureFromImage(car_image);
    if (!IsTextureValid(car_texture))
        return 0;

    Color background = (Color){46, 52, 64, 255};

    Bird bird = {0}; // our player
    bird.m_pos = (Vector2){100, 200};
    bird.m_size = 63;
    bird.m_vel = 0;
    bird.m_color = (Color){216, 222, 233, 255};
    bird.m_collisionRec = (Rectangle){bird.m_pos.x + (bird.m_size * 0.5), bird.m_pos.y + (bird.m_size * 0.5), COLLISION_SIZE, COLLISION_SIZE};
    bird.m_texture = car_texture;
    
    Tube tubesTop[MAX_TUBES];
    Tube tubesBottom[MAX_TUBES];
    
    Cloud clouds[MAX_CLOUDS];
    for (int i = 0; i < MAX_CLOUDS; i++) {
        SpawnCloud(&clouds[i], GetRandomValue(0, screenWidth));
    }

    // spawn the tubes
    RestartGame(&bird, tubesTop, tubesBottom);

    double nextSpawn = 0;

    while (!WindowShouldClose()) {
        float frametime = GetFrameTime();
        double time = GetTime();

        UpdateBird(&bird, frametime);
        
        for (int i = 0; i < MAX_TUBES; i++) {
            UpdateTube(&tubesTop[i], frametime);
            UpdateTube(&tubesBottom[i], frametime);

            if (CheckCollisionRecs(tubesTop[i].m_collisionRec, bird.m_collisionRec)
            || CheckCollisionRecs(tubesBottom[i].m_collisionRec, bird.m_collisionRec))
                paused = true;
        }

        // spawn new tubes at intervals
        if (!paused && time >= nextSpawn) {
            nextSpawn = time + SPAWN_INTERVAL_SECS;
    
                for (int i = 0; i < MAX_TUBES; i++) {
                // recycle when not visible
                if (tubesTop[i].m_pos.x + tubesTop[i].m_vsize.x < 0) {
                    // find the farthest (é essa a palavra certa?) tube to spawn after it
                    float farthestX = 0;
                    for (int j = 0; j < MAX_TUBES; j++) {
                        if (tubesTop[j].m_pos.x > farthestX) {
                            farthestX = tubesTop[j].m_pos.x;
                        }
                    }
                    SpawnTubePair(&tubesTop[i], &tubesBottom[i], farthestX + 300);
                }
            }
        }

        if (paused && IsKeyPressed(KEY_ENTER)) {
            paused = false;
            RestartGame(&bird, tubesTop, tubesBottom);
        }

        for (int i = 0; i < MAX_CLOUDS; i++) {
            UpdateCloud(&clouds[i], frametime);
        }

        BeginDrawing();

        ClearBackground(background);

        // draw clouds first
        for (int i = 0; i < MAX_CLOUDS; i++) {
            DrawCloud(&clouds[i]);
        }
        
        //DebugDrawCollision(&bird);
        
        for (int i = 0; i < MAX_TUBES; i++) {
            DrawTube(&tubesTop[i]);
            DrawTube(&tubesBottom[i]);
            //DebugDrawCollisionTube(&tubesTop[i]);
            //DebugDrawCollisionTube(&tubesBottom[i]);
        }
        
        DrawBird(&bird);
        
        if (paused) {
            int width = MeasureText(DEATH_TEXT, 32);
            int x = screenWidth*0.5 - (width*0.5), y = screenHeight*0.5 - 16;
            DrawText(DEATH_TEXT, x + 2, y + 2, 32, BLACK);
            DrawText(DEATH_TEXT, x, y, 32, bird.m_color);
        }

        EndDrawing();
    }

    UnloadTexture(car_texture);
    UnloadImage(car_image);
    CloseWindow();
    return 0;
}

int DrawBird(Bird *bird) {
    if (!bird)
        return 0;

    //DrawRectangle(bird->m_pos.x, bird->m_pos.y, bird->m_size, bird->m_size, bird->m_color);
    //DrawTextureV(bird->m_texture, bird->m_pos, WHITE);
    DrawTextureEx(bird->m_texture, bird->m_pos, bird->m_vel/45, 1.0f, WHITE);
    return 1;
}

int UpdateBird(Bird *bird, float frametime) {
    if (!bird)
        return 0;

    if (paused)
        return 1;

    bird->m_vel += GRAVITY;

    if (IsKeyPressed(KEY_SPACE))
        bird->m_vel = -300;

    bird->m_pos.y += bird->m_vel * frametime;
    bird->m_collisionRec.x = bird->m_pos.x + (bird->m_size * 0.5) - (COLLISION_SIZE * 0.5);
    bird->m_collisionRec.y = bird->m_pos.y + (bird->m_size * 0.5) - (COLLISION_SIZE * 0.5);

    if (bird->m_collisionRec.y > screenHeight || bird->m_collisionRec.y < 0)
        paused = true;

    return 1;
}

int DrawTube(Tube *tube) {
    if (!tube)
        return 0;

    DrawRectangle(tube->m_pos.x, tube->m_pos.y, tube->m_vsize.x, tube->m_vsize.y, tube->m_color);
    return 1;
}

int UpdateTube(Tube *tube, float frametime) {
    if (!tube)
        return 0;

    if (paused)
        return 1;

    tube->m_pos.x += TUBE_SPEED * frametime;
    tube->m_collisionRec.x = tube->m_pos.x;
    tube->m_collisionRec.y = tube->m_pos.y;
    return 1;
}

void SpawnTubes(Tube *top, Tube *bottom) {
    // random height for the top tube
    int topHeight = GetRandomValue(MIN_TUBE_HEIGHT, MAX_TUBE_HEIGHT);

    top->m_pos = (Vector2){screenWidth, 0};
    top->m_vsize = (Vector2){100, topHeight};
    top->m_collisionRec = (Rectangle){top->m_pos.x, top->m_pos.y, top->m_vsize.x, top->m_vsize.y};
    top->m_color = GREEN;

    // position the bottom tube right after the gap
    bottom->m_pos = (Vector2){screenWidth, topHeight + GAP_SIZE};
    bottom->m_vsize = (Vector2){100, screenHeight - (topHeight + GAP_SIZE)};
    bottom->m_collisionRec = (Rectangle){bottom->m_pos.x, bottom->m_pos.y, bottom->m_vsize.x, bottom->m_vsize.y};
    bottom->m_color = GREEN;
}

void SpawnTubePair(Tube *top, Tube *bottom, float startX) {
    int topHeight = GetRandomValue(MIN_TUBE_HEIGHT, MAX_TUBE_HEIGHT);
    int gapSize = GAP_SIZE + GetRandomValue(-50, 50);

    top->m_pos = (Vector2){startX, 0};
    top->m_vsize = (Vector2){100, topHeight};
    top->m_collisionRec = (Rectangle){top->m_pos.x, top->m_pos.y, top->m_vsize.x, top->m_vsize.y};
    top->m_color = (Color){163, 190, 140, 255};

    bottom->m_pos = (Vector2){startX, topHeight + gapSize};
    bottom->m_vsize = (Vector2){100, screenHeight - (topHeight + gapSize)};
    bottom->m_collisionRec = (Rectangle){bottom->m_pos.x, bottom->m_pos.y, bottom->m_vsize.x, bottom->m_vsize.y};
    bottom->m_color = (Color){163, 190, 140, 255};
}

int DebugDrawCollisionBird(Bird *bird) {
    if (!bird)
        return 0;

    DrawRectangleRec(bird->m_collisionRec, RED);
    return 1;
}

int DebugDrawCollisionTube(Tube *tube) {
    if (!tube)
        return 0;

    DrawRectangleRec(tube->m_collisionRec, RED);
    return 1;
}

int RestartGame(Bird *bird, Tube tubesTop[MAX_TUBES], Tube tubesBottom[MAX_TUBES]) {
    if (!bird)
        return 0;

    if (!tubesTop || !tubesBottom)
        return 0;

    bird->m_pos.y = 200;
    bird->m_vel = 0;

    for (int i = 0; i < MAX_TUBES; i++) {
        float startX = screenWidth + i * 300; // space tubes out
        SpawnTubePair(&tubesTop[i], &tubesBottom[i], startX);
    }
    return 1;
}

int SpawnCloud(Cloud *cloud, float startX) {
    if (!cloud)
        return 0;

    cloud->m_pos.x = startX;
    cloud->m_pos.y = GetRandomValue(50, screenHeight / 2);
    cloud->m_parts = GetRandomValue(2, MAX_PARTS); // how many ellipses in this cloud
    cloud->m_color = ColorFromHSV(220, 0.28, (float)GetRandomValue(1, 100)/100 /*0.42*/);
    cloud->m_speed = GetRandomValue(-40, -20); // slower than tubes

    for (int i = 0; i < cloud->m_parts; i++) {
        cloud->m_size[i].x = GetRandomValue(50, 100);
        cloud->m_size[i].y = GetRandomValue(25, 50);
        // offset relative to main cloud pos
        cloud->m_offset[i].x = i * (cloud->m_size[0].x * 0.6f);
        cloud->m_offset[i].y = GetRandomValue(-10, 10);
    }

    return 1;
}

int DrawCloud(Cloud *cloud) {
    if (!cloud)
        return 0;

    for (int i = 0; i < cloud->m_parts; i++) {
        DrawEllipse(
            cloud->m_pos.x + cloud->m_offset[i].x,
            cloud->m_pos.y + cloud->m_offset[i].y,
            cloud->m_size[i].x,
            cloud->m_size[i].y,
            cloud->m_color
        );
    }

    return 1;
}

int UpdateCloud(Cloud *cloud, float frametime) {
    if (!cloud)
        return 0;

    if (!paused)
        cloud->m_pos.x += cloud->m_speed * frametime;

    if (cloud->m_pos.x + (cloud->m_size[0].x * cloud->m_parts) < 0) {
        SpawnCloud(cloud, screenWidth + GetRandomValue(0, 200));
    }
    
    return 1;
}