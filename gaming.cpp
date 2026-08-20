#include<iostream> 
#include<cstring>
#include<glew.h>
#include<glut.h>
#include<glu.h>
#include<glm/glm.hpp>
#include<glm/vec3.hpp>
#include<glm/vector_relational.hpp> 
#include<vector>
#include<math.h>
#define STB_IMAGE_IMPLEMENTATION   
#include"stb_image.h" 
#define TINYOBJLOADER_IMPLEMENTATION 
#include<tiny_obj_loader.h>  
#include<al.h>
#include<alc.h>   
#define DR_WAV_IMPLEMENTATION
#include"dr_wav.h" 
#define SW 370
#define SH 370
#define rads 3.141592/180
ALuint buffers[12];
ALuint sources[12];
ALCdevice* device;
ALCcontext* context; 
GLuint texs[37]; 
GLuint animTexs1[5]; 
GLuint animTexs2[5];
GLuint protonPacktexs[5];
float px, py, pz, pay,pax,oldpx,oldpy,oldpz;  
float sped = 0.5;
float vx, vy, vz;
bool gravity, onobject; 
bool leftClick=false;  
bool middleClick = false;
int placeObject = 0; 
bool mouseLock = false;
bool loadWavFile(const char* filename, ALuint* outBuffer, ALuint* outSource)
{
    drwav_int16* pcmData;
    unsigned int channels, sampleRate;
    drwav_uint64 totalSampleCount;

    pcmData = drwav_open_file_and_read_pcm_frames_s16(filename, &channels, &sampleRate, &totalSampleCount, NULL);
    if (!pcmData) {
        std::cerr << "Failed to load WAV file.\n";
        return false;
    }

    ALenum format = (channels == 1) ? AL_FORMAT_MONO16 : AL_FORMAT_STEREO16;
    ALsizei dataSize = static_cast<ALsizei>(totalSampleCount * channels * sizeof(drwav_int16));

    alGenBuffers(1, outBuffer);
    alBufferData(*outBuffer, format, pcmData, dataSize, sampleRate);
    drwav_free(pcmData, NULL);

    alGenSources(1, outSource);
    alSourcei(*outSource, AL_BUFFER, *outBuffer);

    return true;
}

bool collision(float px, float py, float pz, float x1, float x2, float y1, float y2, float z1, float z2)
{
    return(px > x1 && px<x2 && py>y1 && py<y2 && pz>z1 && pz < z2);
}
bool playerballcollide(float px, float py, float pz, float sx, float sy, float sz, float sr)
{
    float dx = px - sx;
    float dy = py - sy;
    float dz = pz - sz;
    float superdist = dx * dx + dy * dy + dz * dz;
    return superdist < sr * sr;
}

GLuint texload(const char* file)
{
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    GLuint texid;
    int channels;
    int texw, texh;
    glGenTextures(1, &texid);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, texid);
    if (!texid)
        std::cout << "Oh snap!!!\n";
    unsigned char* texdata = stbi_load(file, &texw, &texh, &channels, 4);
    if (!texdata)
    {
        std::cerr << "your cooked\n";
        return false;
        exit(1);
    }

    GLenum format = (channels == 4) ? GL_RGBA : (channels == 3) ? GL_RGB : (channels == 1) ? GL_RED : GL_RGB;

    glTexImage2D(GL_TEXTURE_2D, 0, format, texw, texh, 0, format, GL_UNSIGNED_BYTE, texdata);
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

    stbi_image_free(texdata);

    return texid;
}
bool ifdist(float x1, float y1, float z1, float x2, float y2, float z2, float Dthresh)
{
    float dx = x1 - x2;
    float dy = y1 - y2;
    float dz = z1 - z2;
    float dist = dx * dx + dy * dy + dz * dz;
    return dist < Dthresh * Dthresh;
}
void wall(float wx, float wy, float wz, int type, float scalex, float scaley, float scalez, int tex)
{
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, texs[tex]);
    glPushMatrix();
    static float Wx = wx;
    glColor3f(1, 1, 1);
    if (tex == 12)
    {
        static bool dooropen = false;
        if (ifdist(px, py, pz, wx, wy, wz, scalez))
        {
            wx = Wx;
            Wx += 0.1;
        }
        else
        {
            Wx = wx;
        }
        glTranslatef(Wx, wy, wz);
    }
    else
    {
        glTranslatef(wx, wy, wz);
    }
    glScalef(scalex, scaley, scalez);
    if (type == 1)
    {
        glBegin(GL_QUADS);
        glTexCoord2i(0, 1); glVertex3f(-1, -1, 0);
        glTexCoord2i(0, 0); glVertex3f(-1, 1, 0);
        glTexCoord2i(1, 0); glVertex3f(1, 1, 0);
        glTexCoord2i(1, 1); glVertex3f(1, -1, 0);
        glEnd();

        if (collision(px, py, pz, wx - scalex, wx + scalex, wy - (scaley + 0.2), wy + (scaley + 0.4), wz - 0.4, wz + 0.4))
        {
            px = oldpx;
            pz = oldpz;
        }
    }
    if (type == 2)
    {
        glBegin(GL_QUADS);
        glTexCoord2i(0, 1); glVertex3f(0, -1, -1);
        glTexCoord2i(0, 0); glVertex3f(0, 1, -1);
        glTexCoord2i(1, 0); glVertex3f(0, 1, 1);
        glTexCoord2i(1, 1); glVertex3f(0, -1, 1);
        glEnd();

        if (collision(px, py, pz, wx - 0.4, wx + 0.4, wy - (scaley+0.2), wy + (scaley+0.4), wz - scalez, wz + scalez))
        {
            pz = oldpz;
            px = oldpx;
        }
    }
    glPopMatrix();
    glDisable(GL_TEXTURE_2D);
}
void Floor(float x, float y, float z, float scalex, float scalez, int tex)
{
    glPushMatrix();

    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, texs[tex]);

    glTranslatef(x, y, z);
    glScalef(scalex, 1, scalez);
    glColor3f(1, 1, 1);
    glNormal3f(0, 1, 0);
    glBegin(GL_QUADS);
    glTexCoord2f(1, 1);glVertex3f(1, 0, 1);
    glTexCoord2f(1, 0);glVertex3f(-1, 0, 1);
    glTexCoord2f(0, 0); glVertex3f(-1, 0, -1);
    glTexCoord2f(0, 1); glVertex3f(1, 0, -1);
    glEnd();
    if (collision(px, py, pz, x - scalex, x + scalex, y, y + 5, z - scalez, z + scalez))
    {
        onobject = true;
        py = oldpy;
    }
    if (collision(px, py, pz, x - scalex, x + scalex, y - 0.5, y - 0.025, z - scalez, z + scalez))
    {
        py = oldpy;
    }
    glDisable(GL_TEXTURE_2D);
    glPopMatrix();
}

struct object
{
    int tex;
    std::string type; 
    std::string tag; 
    glm::vec3 pos;  
    glm::vec3 rotation; 
    glm::vec3 scale;
    const char* WallType;
    bool active = true;
    void ObjDraw()
    { 
        if (active == true)
        {
            glEnable(GL_TEXTURE_2D);
            if (type == "wall")
            {
                if (WallType == "X")
                {
                    wall(pos.x, pos.y, pos.z, 1, scale.x, scale.y, scale.z, tex);
                }
                if (WallType == "Z")
                    wall(pos.x, pos.y, pos.z, 2, scale.x, scale.y, scale.z, tex);
            }
            if (type == "tile")
            {
                Floor(pos.x, pos.y, pos.z, scale.x, scale.z, tex); 
            }
            if (type == "sphere")
            {
                glPushMatrix();
                GLUquadric* quad = gluNewQuadric();
                gluQuadricTexture(quad, texs[tex]);
                glBindTexture(GL_TEXTURE_2D, texs[tex]);
                glTranslatef(0, 7, 0);
                gluSphere(quad, 3, 73, 73);
                glPopMatrix();
            }
            glDisable(GL_TEXTURE_2D);
        }
    }
}; 
std::vector<object>objectz;
bool initOpenAL()
{
    device = alcOpenDevice(NULL);
    if (!device) { std::cerr << "Failed to open audio device.\n"; return false; }

    context = alcCreateContext(device, NULL);
    if (!context || !alcMakeContextCurrent(context)) {
        std::cerr << "Failed to create or set OpenAL context.\n";
        return false;
    }

    // Good to go!
    return true;
}
void AddObjectToScene(int tex,const char* tag,std::string type,glm::vec3 position,glm::vec3 rotation,glm::vec3 scale)
{
    const char* wallTipo;
    if ((rotation.y == 90) || (rotation.y == -90) && type == "wall")
        wallTipo = "Z";
    else
        wallTipo = "X"; 

    objectz.push_back({tex,tag,type,position,rotation,scale,wallTipo}); 
}

struct playermove
{
    bool left, right, forward, down;
};
playermove move = { false,false,false,false }; 
void Player()
{
    oldpx = px; 
    oldpy = py;
    oldpz = pz;
 
    if (move.forward)
    {
        px += cos((pay + 90)*rads)*sped;
        pz -= sin((pay+90)*rads)*sped;
    }
    if (move.down)
    {
        px -= cos((pay + 90) * rads)*sped;
        pz += sin((pay + 90) * rads)*sped;
    }
    if (move.left == true)
    {
        px -= cos(pay * rads)*sped;
        pz += sin(pay  * rads)*sped;
    }
    if (move.right == true)
    {
        px += cos(pay * rads)*sped;
        pz -= sin(pay * rads)*sped;
    }
   
    px += vx;
    py += vy;
    pz += vz;
    glRotatef(-pax, 1, 0, 0);
    glRotatef(-pay, 0, 1, 0);
    glTranslatef(-px,-py,-pz);
}
void animatedSprite(glm::vec3 pos, float scalex, float scaley, int id, int framecount)
{
    glPushMatrix();
    glDepthMask(0);
    static int frame = 1;
    glEnable(GL_TEXTURE_2D);
    switch (id)
    {
    case(1):
    {
        glBindTexture(GL_TEXTURE_2D, animTexs1[frame]);
    }
    break;
    case(2):
    {
        glBindTexture(GL_TEXTURE_2D, animTexs2[frame]);
    }
    break;
    case(17):
    {
        glBindTexture(GL_TEXTURE_2D, protonPacktexs[frame]);
    }
    break;
    }

    float distx = px - pos.x;
    float distz = pz - pos.z;
    float SpriteAngle = (atan2(distx, distz) * (180 / 3.14159));
    glTranslatef(pos.x, pos.y, pos.z);
    glRotatef(SpriteAngle, 0, 1, 0);
    glScalef(scalex, scaley, 1);
    glColor4f(1, 1, 1, 1);
    glBegin(GL_QUADS);
    glTexCoord2f(0, 0);glVertex3f(1, 1, 0);
    glTexCoord2f(1, 0);glVertex3f(-1, 1, 0);
    glTexCoord2f(1, 1);glVertex3f(-1, -1, 0);
    glTexCoord2f(0, 1);glVertex3f(1, -1, 0);
    glEnd();
    static float timer = 0;
    timer += 0.1;


    if (timer > 10)
    {
        frame += 1;
        timer = 0;
    }

    if (frame > framecount)
    {
        frame = 1;
    }


    if (collision(px, py, pz, pos.x - scalex, pos.x + scalex, pos.y - scaley, pos.y + scaley, pos.z - 1, pos.z + 1))
    {
        px = oldpx;pz = oldpz;
        float distY = py - pos.y;
        if (distY < 1 + scaley)
        {
            onobject = true;
            py = oldpy;
        }
    }

    glDisable(GL_TEXTURE_2D);
    glDepthMask(1);
    glPopMatrix();
}
void playerDraw()
{
    glPushMatrix();
    glDepthMask(0);
    static int frame = 1;
    glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, animTexs1[frame]); 
    glTranslatef(px,py,pz);
    glRotatef(pay,0,1,0);
    glScalef(4,4,1);
    glColor4f(1, 1, 1, 1);
    glBegin(GL_QUADS);
    glTexCoord2f(0, 0);glVertex3f(1, 1, 0);
    glTexCoord2f(1, 0);glVertex3f(-1, 1, 0);
    glTexCoord2f(1, 1);glVertex3f(-1, -1, 0);
    glTexCoord2f(0, 1);glVertex3f(1, -1, 0);
    glEnd(); 
    static float timer = 0;
    if (move.down || move.forward || move.left || move.right)
    {
        timer += 0.1;
        if (timer > 1)
        {
            frame += 1;
            timer = 0;
        }
        if (frame > 4)
        {
            frame = 1;
        }
    }

    glDisable(GL_TEXTURE_2D);
    glDepthMask(1);
    glPopMatrix();
}
void Player3d()
{
    glDepthMask(0);
    oldpx = px;
    oldpy = py;
    oldpz = pz;

    if (move.forward)
    {
        px += cos((pay - 90) * rads) * sped;
        pz -= sin((pay - 90) * rads) * sped;
    }
    if (move.down)
    {
        px -= cos((pay - 90) * rads) * sped;
        pz += sin((pay - 90) * rads) * sped;
    }
    if (move.left == true)
    {
        px += cos(pay * rads) * sped;
        pz -= sin(pay * rads) * sped;
    }
    if (move.right == true)
    {
        px -= cos(pay * rads) * sped;
        pz += sin(pay * rads) * sped;
    }
    px += vx;
    py += vy;
    pz += vz;

    float camx, camz, camy;
    camx = px - sin(pay * rads) * 12;
    camz = pz - cos(pay * rads) * 12;
    camy = py + 7;
    gluLookAt(camx, camy, camz, px, py, pz, 0, 1, 0); 
    glDepthMask(1);

}
void reshape(int w, int h)
{
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(67,w/h, 1, 100000);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}
void shutdownaudio()
{
    alcMakeContextCurrent(NULL);
    alcDestroyContext(context);
    alcCloseDevice(device);
} 
void spawnObject()
{
    glPushMatrix();
    static float C = 0;
    C += 3; 
    static float size = 1;
    static bool expand = true, deflate = false; 
    if (expand == true)
        size += 0.3; 
    if (deflate == true)
        size -= 0.3; 
    if (size > 7)
    {
        expand = false;
        deflate = true;
    } 
    if (size < 0.3)
    {
        expand = true;
        deflate = false;
    }
    glColor3f(sin(C),sin(C)*2, cos(C));
    glTranslatef(0,0,0); 
    glScalef(size,size,size);
    glutSolidTeapot(1); 
    float dx = px - 0;
    float dy = py - 0;
    float dz = pz - 0; 
    float Dist = sqrt(dx*dx+dy*dy+dz*dz);
    if (collision(px,py,pz,0-size,0+size,0-size,0+size,0-size,0+size))
    {
        vx += dx / Dist; 
        vy += dy / Dist;
        vz += dz / Dist;
    }
    glPopMatrix();
}
void quadrant(float x, float y, float z, float scalex, float scaley, float scalez, int tex)
{
   
        Floor(x, y, z, scalex, scalez, tex);
        wall(x - scalex, y + scaley, z, 2, scalex, scaley, scalez, tex);
        wall(x + scalex, y + scaley, z, 2, scalex, scaley, scalez, tex);
        Floor(x, y + (scaley * 2), z, scalex, scalez, tex);
        wall(x, y + scaley, z - scalez, 1, scalex, scaley, scalez, tex);
        wall(x, y + scaley, z + scalez, 1, scalex, scaley, scalez, tex);
}

struct building
{
    glm::vec3 pos;
    glm::vec3 scale;
    int tex; 
    void buildingLoad()
    {
        scale.y = rand() % 128; 
        scale.x = rand() % 128;
        scale.z = rand() % 128;
        pos.y = 30;
        pos.x = (rand() % 300)*2;
        pos.z = (rand() % 300)*2;
        tex = 3;
        objectz.push_back({tex,"wall","",glm::vec3(pos.x+scale.x,pos.y,pos.z),glm::vec3(0,0,0),scale,"Z"}); 
        objectz.push_back({ tex,"wall","",glm::vec3(pos.x - scale.x,pos.y,pos.z),glm::vec3(0,0,0),scale,"Z" });
        objectz.push_back({ tex,"wall","",glm::vec3(pos.x ,pos.y,pos.z+scale.z),glm::vec3(0,0,0),scale,"X" });
        objectz.push_back({ tex,"wall","",glm::vec3(pos.x,pos.y,pos.z-scale.z),glm::vec3(0,0,0),scale,"X" });
        objectz.push_back({ tex,"tile","",glm::vec3(pos.x,pos.y-scale.y,pos.z ),glm::vec3(0,0,0),scale,});
        objectz.push_back({ tex,"tile","",glm::vec3(pos.x,pos.y+scale.y,pos.z),glm::vec3(0,0,0),scale,});
    }
};
std::vector<building>buildingz;
struct block
{
    int x, y, z;
    int tex = 1;
    bool active = false;
    float angle = 0;
    void blockDrawer()
    {
        if (active == true)
        {
            if (ifdist(px, py, pz, x, y, z, 37))
            {
                glPushMatrix();
                glRotatef(angle, 0, 1, 0);
                quadrant(x, y, z, 2, 2, 2, tex);
                glPopMatrix();
            }
        }
    }
};
std::vector<block>blockz;
void keyboard1(unsigned char key, int, int)
{
    if (key == 'w')
        move.forward = true;
    if (key == 's')
        move.down = true;
    if (key == 'a')
        move.left = true;
    if (key == 'd')
        move.right = true;
    if (key == 'p')
        exit(0);
    if (key == 32)
        vy += 5;
    if (key == 8)
    { 
        if(blockz.size()>0)
        blockz.pop_back();
    }
    switch (key)
    {
    case('0'):
    {
        placeObject = 0;
    }
    break;
    case('1'):
    {
        placeObject = 1;
    }
    break;
    case('2'):
    {
        placeObject = 2;
    }
    break; 
    case('3'):
        placeObject = 3; 
        break;
    case('4'):
        placeObject = 4;
    case('5'):
        placeObject = 5;
    case('6'):
        placeObject = 6;
    case('7'):
        placeObject = 7;
        break;
        break;
        break;
        break;

    }
    glutPostRedisplay();
}
void keyboard2(unsigned char key, int, int)
{
    if (key == 'w')
        move.forward = false;
    if (key == 's')
        move.down = false;
    if (key == 'a')
        move.left = false;
    if (key == 'd')
        move.right = false;
    glutPostRedisplay();
} 
void special1(int key,int,int)
{
    static int timer = 0;
    static bool timerOn = false;
    if(timerOn==true)
    timer += 1;
    if (key == GLUT_KEY_HOME)
    {
        timerOn = true;
        if (mouseLock == false)
        {
            if (timer > 4)
            {
                mouseLock = true;
                timerOn = false;
                timer = 0;
            
            }
           
        }
           
        if (timer > 4)
        {
            if (mouseLock == true)
            {
                mouseLock = false;
                timerOn = false;
                timer = 0;
            }
               
        }
        
    }
   
     
    
    glutPostRedisplay();
} 
void special2(int key, int, int)
{

    glutPostRedisplay();
}
bool AreYoulookingAt(float targetX, float targetY, float targetZ)
{
    float dirX = cos((pay + 90) * rads);
    float dirZ = sin((pay + 90) * rads);
    float dirY = cos((pax + 90) * rads);
    float dx = targetX - px;
    float dy = targetY - py;
    float dz = targetZ - pz;
    float tolerance =7;
    float dotProduct = dirX * dx + dirY * dy + dirZ * dz;
    return(dotProduct > 0 && abs(dx) < tolerance && abs(dy) < tolerance && abs(dz) < tolerance);
} 
void Sprite(glm::vec3 pos, float scalex, float scaley,glm::vec3 rotation, int tex)
{
    glPushMatrix();
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D,texs[tex]);
  
    glTranslatef(pos.x, pos.y, pos.z);
    glRotatef(rotation.x, 1, 0, 0);
    glRotatef(rotation.y, 0, 1, 0);
    glRotatef(rotation.z, 0, 0, 1);
    glScalef(scalex, scaley, 1);
    glColor4f(1, 1, 1, 1);
    glBegin(GL_QUADS);
    glTexCoord2f(0, 0);glVertex3f(1, 1, 0);
    glTexCoord2f(1, 0);glVertex3f(-1, 1, 0);
    glTexCoord2f(1, 1);glVertex3f(-1, -1, 0);
    glTexCoord2f(0, 1);glVertex3f(1, -1, 0);
    glEnd();

    if (collision(px, py, pz, pos.x - scalex, pos.x + scalex, pos.y - scaley, pos.y + scaley, pos.z - 1, pos.z + 1))
    {
        px = oldpx;pz = oldpz;
        float distY = py - pos.y;
        if (distY < 1 + scaley)
        {
            onobject = true;
            py = oldpy;
        }
    }

    glDisable(GL_TEXTURE_2D);
    glPopMatrix();
}

void cityBuilder()
{
    for (int i = 0;i < 12;i++)
    {
        buildingz.push_back({});
        buildingz[i].buildingLoad();
    }
}

struct Item
{
    glm::vec3 pos;  
    glm::vec2 size;
    int item=0; 
    bool collected = false;
    void ItemDraw()
    {
        static int id;
        static int frameCount=0;
        switch (item)
        {
        case(0):
        { 
            id = 17;
            frameCount = 4;
        }
        break; 
        case(1): 
        {
            id = 18;
        } 
        break;
        }
        if (collected == false)
        {
            animatedSprite(pos, size.x, size.y, id, frameCount); 
            if (collision(px, py, pz, pos.x - size.x, pos.x + size.x, pos.y - size.y, pos.y + size.y, pos.z - 1, pos.z + 1))
                collected = true;
        }
        else
        {
            switch (item)
            {
            case(0): 
            {
                glRotatef(pay,0,1,0);
                Sprite(glm::vec3(px,py,pz), size.x, size.y, glm::vec3(0, 0, 0), 6);
            } 
            break;
            }
        }
    }
};
std::vector<Item>itemz;
struct gear
{
    glm::vec3  pos; 
    float kineticEnergy=0;
    std::string direction="Y"; 
    bool active = true;
    void GearDrawer()
    { 
        if (active == true)
        {
            glPushMatrix();
            glEnable(GL_TEXTURE_2D);
            glBindTexture(GL_TEXTURE_2D, texs[4]);
            kineticEnergy *= 0.9;
            static float angle = 0;
            angle += kineticEnergy;
            glTranslatef(pos.x, pos.y + 2, pos.z);
            glScalef(2, 2, 2);
            glColor3f(1, 1, 1);
            if (direction == "Y")
            {
                glRotatef(angle, 0, 1, 0);
                glBegin(GL_QUADS);
                glNormal3f(0, 0, 1);
                glTexCoord2i(0, 1); glVertex3f(-1, 0, -1);
                glTexCoord2i(0, 0); glVertex3f(-1, 0, 1);
                glTexCoord2i(1, 0); glVertex3f(1, 0, 1);
                glTexCoord2i(1, 1); glVertex3f(1, 0, -1);
                glEnd();

            }
            if (direction == "Z")
            {
                glRotatef(angle, 0, 0, 1);
                glBegin(GL_QUADS);
                glNormal3f(0, 0, 1);
                glTexCoord2i(0, 1); glVertex3f(-1, -1, 0);
                glTexCoord2i(0, 0); glVertex3f(-1, 1, 0);
                glTexCoord2i(1, 0); glVertex3f(1, 1, 0);
                glTexCoord2i(1, 1); glVertex3f(1, -1, 0);
                glEnd();


            }
            if (direction == "X")
            {
                glRotatef(angle, 1, 0, 0);
                glBegin(GL_QUADS);
                glNormal3f(0, 0, 1);
                glTexCoord2i(0, 1); glVertex3f(0, -1, -1);
                glTexCoord2i(0, 0); glVertex3f(0, -1, 1);
                glTexCoord2i(1, 0); glVertex3f(0, 1, 1);
                glTexCoord2i(1, 1); glVertex3f(0, 1, -1);
                glEnd();

            }
            if (leftClick == true)
                kineticEnergy += 0.1;
            glDisable(GL_TEXTURE_2D);
            glPopMatrix();
        }
    }
}; 

std::vector<gear>gearz;

struct Wall
{
    float wx, wy, wz;
    int tex;
    const char* type;
    int scalex, scaley, scalez;
    std::string doordir;
    float WX, WY, WZ; 
    bool active = true;
    void WallDraw()
    { 
        if (active == true)
        {
            glEnable(GL_TEXTURE_2D);
            glBindTexture(GL_TEXTURE_2D, texs[tex]);
            glPushMatrix();
            float distx = px - wx;
            float distz = pz - wz;
            float disty = py - wy;
            float dist = sqrt(distx * distx + disty * disty + distz * distz);


            if (tex == 11)
            {
                if (dist < scaley)
                {
                    wx = WX;
                    if (doordir == "up")
                    {
                        WY += 0.1;
                    }
                    else if (doordir == "down")
                    {
                        WY -= 0.1;
                    }
                    if (doordir == "right")
                    {
                        WX += 0.1;
                    }
                    else if (doordir == "left")
                    {
                        WX -= 0.1;
                    }
                    if (doordir == "forward")
                    {
                        WZ += 0.1;
                    }
                    else if (doordir == "backward")
                    {
                        WZ -= 0.1;
                    }
                }
                else
                {
                    WX = wx;
                    WY = wy;
                    WZ = wz;
                }
                glTranslatef(WX, WY, WZ);
            }
            else
            {
                glTranslatef(wx, wy, wz);
            }

            glColor3f(1, 1, 1);
            glScalef(scalex, scaley, scalez);
            if (type == "X")
            {
                glBegin(GL_QUADS);
                glTexCoord2i(0, 1); glVertex3f(-1, -1, 0);
                glTexCoord2i(0, 0); glVertex3f(-1, 1, 0);
                glTexCoord2i(1, 0); glVertex3f(1, 1, 0);
                glTexCoord2i(1, 1); glVertex3f(1, -1, 0);
                glEnd();

                if (collision(px, py, pz, wx - scalex, wx + scalex, wy - (scaley+0.3), wy + (scaley+0.4), wz - 0.4, wz + 0.4))
                {
                    px = oldpx;
                    pz = oldpz;
                }
            }
            if (type == "Z")
            {
                glBegin(GL_QUADS);
                glTexCoord2i(0, 1); glVertex3f(0, -1, -1);
                glTexCoord2i(0, 0); glVertex3f(0, 1, -1);
                glTexCoord2i(1, 0); glVertex3f(0, 1, 1);
                glTexCoord2i(1, 1); glVertex3f(0, -1, 1);
                glEnd();

                if (collision(px, py, pz, wx - 0.4, wx + 0.4, wy - (scaley+0.3), wy + (scaley+0.4), wz - scalez, wz + scalez))
                {
                    pz = oldpz;
                    px = oldpx;
                }
            }

            glPopMatrix();
            glDisable(GL_TEXTURE_2D);
        }
    }
}; 
std::vector<Wall>wallz;

struct tile
{
    float fx, fy, fz;
    float scalex, scaley, scalez;
    int tex; 
    bool active = true;
    void Floor()
    { 
        if (active == true)
        {
                glPushMatrix();
                glEnable(GL_TEXTURE_2D);
                glBindTexture(GL_TEXTURE_2D, texs[tex]);

                glTranslatef(fx, fy, fz);
                glScalef(scalex, scaley, scalez);
                glColor3f(1, 1, 1);
                glNormal3f(0, 1, 0);
                glBegin(GL_QUADS);
                glTexCoord2f(1, 1);glVertex3f(1, 0, 1);
                glTexCoord2f(1, 0);glVertex3f(-1, 0, 1);
                glTexCoord2f(0, 0); glVertex3f(-1, 0, -1);
                glTexCoord2f(0, 1); glVertex3f(1, 0, -1);
                glEnd();
                if (collision(px, py, pz, fx - scalex, fx + scalex, fy, fy+5, fz - scalez, fz + scalez))
                {
                    onobject = true;
                    py = oldpy;
                }
                if (collision(px, py, pz, fx - scalex, fx + scalex, fy - 0.5, fy-0.025, fz - scalez, fz + scalez))
                {                  
                    py = oldpy;
                }
                glDisable(GL_TEXTURE_2D);
                glPopMatrix();  
        }
    }

};
std::vector<tile>tilez;

struct character
{
    glm::vec3 pos;  
    glm::vec3 rotation;
    glm::vec3 scale; 
    std::string characterID; 
    float NPCspeed=0.37;  
    float timer = 0; 
    int direction = 0; 
    glm::vec3 velocity;
    void characterDraw()
    { 
        pos += velocity;
        velocity *= 0.9;
        float TimerRate = 0.1;
        timer += TimerRate;
        timer += 0.1; 
      
        switch (direction)
        {
        case(0):
        {
            pos.x += NPCspeed;
        }
        break;
        case(1):
        {
            pos.x -= NPCspeed;
        }
        break;
        case(2):
        {
            pos.z += NPCspeed;
        }
        break;
        case(3):
        {
            pos.z -= NPCspeed;
        }
        break;
        }
        if (timer > 7)
        {
         direction = rand() % 4; 
         timer = 0;
        }
        if (characterID=="MetalMan")
        {      
            animatedSprite(pos, scale.x, scale.y, 1, 3); 
        }
    }
};
std::vector<character>characterz;
void gearManager()
{
    for (auto& g : gearz)
    {
        for (auto& g2 : gearz)
        {
            if (ifdist(g.pos.x,g.pos.y,g.pos.z,g2.pos.x,g2.pos.y,g2.pos.z,2))
            {
                g2.kineticEnergy += g.kineticEnergy;
            }
        }
    }
} 
void musicMachine(glm::vec3 pos,ALint source)
{
    glPushMatrix();
    quadrant(pos.x,pos.y,pos.z,7,3,3,5);
    if (collision(px,py,pz,pos.x-10,pos.x+10,pos.y-5,pos.y+10,pos.z-5,pos.z+5))
    { 
      
            for (int i = 0;i <12;i++)
            {
                alSourcePause(sources[i]);
            }
            alSourcePlay(source);
        
    }
    glPopMatrix();
}
void SpawnFlooring()
{
    for (int x = -30;x < 30;x++)
    {
        for (int y = -30;y < 30;y++)
        {
            tilez.push_back({ (float)x * 4,-4,(float)y * 4, 2,1,2, 1,true});
        }
    }
}
void display()
{
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	glLoadIdentity();
    Player3d();
   
    for (auto& o : objectz)
        o.ObjDraw();
    
    spawnObject();
    for (auto& g : gearz)
        g.GearDrawer();
    for (auto& b : blockz)
        b.blockDrawer();  
  
    for (auto& w : wallz)
        w.WallDraw(); 
    for (auto& t : tilez)
        t.Floor();
    for (auto& o : objectz)
        o.ObjDraw();
    animatedSprite(glm::vec3(0, 12, 0), 7, 7, 1, 3); 
    animatedSprite(glm::vec3(0, 12,777), 7, 7, 2, 4);
    musicMachine(glm::vec3(100,0,34),sources[0]);
    musicMachine(glm::vec3(0, 0, 34), sources[1]); 
    musicMachine(glm::vec3(150, 0, 34), sources[2]); 
    for (auto& i : itemz)
        i.ItemDraw();
    for (auto& c : characterz)
        c.characterDraw();
    playerDraw();
    glutSwapBuffers();
}
void pacific(int mx, int my)
{
    int dx, dy;
    dx = (SW / 2) - mx;
    dy = (SH / 2) - my;
    pay += (float)dx / 30;
    pax += (float)dy / 30;
} 
void objectInitializer()
{
    AddObjectToScene(1, "test", "tile", glm::vec3(0, -10, 0), glm::vec3(0,0,0), glm::vec3(7,4,7)); 
    AddObjectToScene(1, "Peter", "sphere", glm::vec3(12, 3, 0), glm::vec3(0, 90, 0), glm::vec3(3, 3, 3));
}
void texloader()
{ 
    animTexs1[1] = texload("C:/Commonstuff/guy.png");
    animTexs1[2] = texload("C:/Commonstuff/guy2.png");
    animTexs1[3] = texload("C:/Commonstuff/guy3.png");
    animTexs1[4] = texload("C:/Commonstuff/guy.png");

    animTexs2[1] = texload("C:/Commonstuff/fireman1.png");
    animTexs2[2] = texload("C:/Commonstuff/fireman2.png");
    animTexs2[3] = texload("C:/Commonstuff/fireman3.png");
    animTexs2[4] = texload("C:/Commonstuff/fireman4.png");
    protonPacktexs[1] = texload("C:/Commonstuff/protonpack1.png"); 
    protonPacktexs[2] = texload("C:/Commonstuff/protonpack2.png");
    protonPacktexs[3] = texload("C:/Commonstuff/protonpack3.png");
    protonPacktexs[4] = texload("C:/Commonstuff/protonpack4.png");  
    texs[1] = texload("C:/Commonstuff/moon.png"); 
    texs[2] = texload("C:/Commonstuff/digital.png"); 
    texs[3] = texload("C:/Commonstuff/greysky.png"); 
    texs[4] = texload("C:/Commonstuff/BrassGear.png"); 
    texs[5] = texload("C:/Commonstuff/MUSIC.png"); 
    texs[6] = texload("C:/Commonstuff/neutronaWand.png");
} 
void ItemInitializer()
{
    itemz.push_back({glm::vec3(41,7,135),glm::vec3(3,3,3),0});
}
void SoundManager()
{
    loadWavFile("C:/Commonstuff/launchBase1.wav",&buffers[0],&sources[0]);
    alSourcei(sources[0], AL_LOOPING, AL_TRUE);
    loadWavFile("C:/Commonstuff/GeneGadget.wav", &buffers[1], &sources[1]);
    alSourcei(sources[0], AL_LOOPING, AL_TRUE);
    loadWavFile("C:/Commonstuff/gb1.wav", &buffers[2], &sources[2]);
    alSourcei(sources[0], AL_LOOPING, AL_TRUE);
    alSourcePlay(sources[0]);
}
void characterLoader(glm::vec3 pos, glm::vec3 rotation,glm::vec3 scale,std::string ID)
{
    characterz.push_back({pos,rotation,scale,ID});
}
void mouseclick(int button, int state, int mx, int my)
{

    float pdx = px + cos((pay + 90) * rads);
    float pdy = (py-4) + sin((pax)*rads);
    float pdz = pz - sin((pay + 90) * rads);
    static float timer = 0;
    timer += 0.9;
    static bool ClickPossible = true;
    if (ClickPossible == false)
    {
        if (timer > 2)
        {
            ClickPossible = true;
            timer = 0;
        }

    }
   
    if (button == GLUT_MIDDLE_BUTTON)
    { 
        if (ClickPossible == true)
        {
            switch (placeObject)
            {
            case(1):
            {
                for (auto& w : wallz)
                {
                    if (AreYoulookingAt(w.wx, w.wy, w.wz))
                    {
                        w.active = false;
                    }
                }
                for (auto& o : objectz)
                { 
                    if (o.type == "wall" && o.WallType == "X")
                    {
                        if (AreYoulookingAt(o.pos.x, o.pos.y, o.pos.z))
                            o.active = false;
                    }
                   
                }
            }
            break;
            case(2):
            {
                for (auto& w : wallz)
                {
                    if (AreYoulookingAt(w.wx, w.wy, w.wz))
                    {
                        w.active = false;
                    }
                }
                for (auto& o : objectz)
                {
                    if (o.type == "wall" && o.WallType == "Z")
                    {
                        if (AreYoulookingAt(o.pos.x, o.pos.y, o.pos.z))
                            o.active = false;
                    }

                }
            }
            break;
            case(3):
            {
                for (auto& t : tilez)
                {
                    if (AreYoulookingAt(t.fx, t.fy, t.fz))
                    {
                        t.active = false;
                    }
                }
            }
            break;
            case(4):
            {
                for (auto& g : gearz)
                {
                    if (AreYoulookingAt(g.pos.x, g.pos.y, g.pos.z))
                    {
                        g.active = false;
                    }
                }
            }
            break;
            }
            ClickPossible = false;
        }
    }
    if (button == GLUT_LEFT)
    {
        leftClick = true;
        int blockPlaceX = round(pdx / 4) * 4;
        int blockPlaceY = round(pdy / 4) * 4;
        int blockPlaceZ = round(pdz / 4) * 4;
        
            if (ClickPossible == true)
            {
                switch (placeObject)
                {
                case(1):
                {
                    objectz.push_back({2,"wall","",glm::vec3((float)blockPlaceX,(float)blockPlaceY,(float)blockPlaceZ),glm::vec3(0,0,0),glm::vec3(4,4,1),"X" });
                  //  wallz.push_back({ (float)blockPlaceX,(float)blockPlaceY,(float)blockPlaceZ,2,"X",4,4,1 });
                }
                break;
                case(2):
                {
                   // wallz.push_back({ (float)blockPlaceX,(float)blockPlaceY,(float)blockPlaceZ,2,"Z",1,4,4 });
                    objectz.push_back({2,"wall","",glm::vec3((float)blockPlaceX,(float)blockPlaceY,(float)blockPlaceZ),glm::vec3(0,0,0),glm::vec3(1,4,4),"Z" });
                }
                break;
                case(3):
                {
                    pdy = (py-5)+sin((pax)*rads);
                    tilez.push_back({ (float)blockPlaceX,(float)blockPlaceY,(float)blockPlaceZ,4,1,4,2});
                }
                break; 
                case(4): 
                {
                 gearz.push_back({glm::vec3(blockPlaceX,blockPlaceY,blockPlaceZ)});
                } 
                break;
                }

                ClickPossible = false;
            }
    }
    else
        leftClick = false; 
    if (button == GLUT_RIGHT_BUTTON)
        sped = 1;
    if (button != GLUT_RIGHT_BUTTON)
        sped = 0.1;
    glutPostRedisplay();
}
void Initializer()
{  
    ItemInitializer();
    gravity = true;
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    GLfloat diffuse[] = { 1,1,1,1 };
    GLfloat specular[] = { 1,1,1,1 };
    GLfloat matspec[] = { 1.0,1.0,1.0,1.0 };
    GLfloat shiny[] = { 100 };
    GLfloat ambeint[] = { 0.2,0.2,0.2,1.0 };
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL);
    glShadeModel(GL_SMOOTH);
    glColorMaterial(GL_FRONT, GL_SHININESS);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, shiny);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, matspec);
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, diffuse);
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, ambeint);
    glLightfv(GL_LIGHT0, GL_AMBIENT, ambeint);  
    glLightfv(GL_LIGHT0, GL_DIFFUSE, diffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, specular);
    texloader();
    objectInitializer(); 
    objectz.push_back({ 1,"sphere","",glm::vec3(-77,37,7),glm::vec3(0,0,0),glm::vec3(7,7,7)}); 
    objectz.push_back({ 1,"sphere","",glm::vec3(7,37,7),glm::vec3(0,0,0),glm::vec3(7,7,7) });
    for(int i=0;i<12;i++)
    characterLoader(glm::vec3(3*i, 3, 37), glm::vec3(0, 0, 0), glm::vec3(7, 7, 0), "MetalMan");
    SpawnFlooring();
    cityBuilder();
}
void timer(int)
{  
    if (mouseLock == true)
    {
        glutWarpPointer(SW / 2, SH / 2);
        glutSetCursor(0);
    }
   
    glutPostRedisplay();
    glutTimerFunc(10,timer,0);  
    vx *= 0.9; 
    vz *= 0.9;
    if (onobject == true)
        gravity = false; 

    if (!onobject == true)
        gravity =true;
    else
        gravity = false;
    
    gravity = true;
    if (gravity)
    {
        vy = -0.3;
    }
    if (!gravity)
        vy = 0;  
}
int main(int argc,char* args[])
{
	glutInitDisplayMode(GLUT_RGB|GLUT_DOUBLE|GLUT_DEPTH);
	glutInitWindowPosition(100,100);
	glutInitWindowSize(SW, SH); 
    glutCreateWindow("Praise JESUS CHRIST!!!");
    initOpenAL();
    glewInit(); 
    SoundManager();
    Initializer();
    glutSpecialFunc(special1);
    glutSpecialUpFunc(special2);
    glutKeyboardFunc(keyboard1);
    glutKeyboardUpFunc(keyboard2);
    glutPassiveMotionFunc(pacific);
    glutTimerFunc(0,timer,0);
    glutMouseFunc(mouseclick);
	glutDisplayFunc(display);
    glutReshapeFunc(reshape);
	glutMainLoop();
	std::cout << "Praise be to GOD!!!\n";
	return 0; 
}