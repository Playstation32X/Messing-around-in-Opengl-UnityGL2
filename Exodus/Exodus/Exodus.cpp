// Exodus.cpp : This file contains the 'main' function. Program execution begins and ends there.
//

#include <iostream>
#include<math.h>
#define GLEW_STATIC
#include<glew.h>
#include<GL/glut.h>
#include<GL/GL.h> 
#include<glm/vec3.hpp>
#include<glm/vector_relational.hpp>
#include<vector>
#include<Windows.h>
#include<mmsystem.h> 
#include<string.h>
#define rads 3.14159/180 
#define STB_IMAGE_IMPLEMENTATION
#include<stb_image.h> 
#define TINYOBJLOADER_IMPLEMENTATION 
#include<tiny_obj_loader.h> 
#define GRIDSIZE 0.7
float prx, pry, px, py, pz; 
bool onobject = true;  
bool gravity;
float speed = 0.3;
GLuint texs[37]; 
float vx, vy, vz;  
float oldpx, oldpy, oldpz; 
std::string placeObjectType;
bool cubecollide(float px, float py, float pz, float x1, float x2, float y1, float y2, float z1, float z2)
{
	return(px > x1 && px<x2 && py>y1 && py<y2 && pz>z1 && pz < z2);
}
bool ifdist(float x1, float y1, float z1, float x2, float y2, float z2, float Dthresh)
{
	float dx = x1 - x2;
	float dy = y1 - y2;
	float dz = z1 - z2;
	float dist = dx * dx + dy * dy + dz * dz;
	return dist < Dthresh * Dthresh;
}
GLuint texload(const char* file)
{
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	int texw, texh, channels;
	unsigned char* filedata = stbi_load(file, &texw, &texh, &channels, 0);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	GLuint textureID;
	glGenTextures(1, &textureID);
	glBindTexture(GL_TEXTURE_2D, textureID);
	if (!filedata)
	{
		exit(1);
	}
	GLenum format = (channels == 4) ? GL_RGBA : (channels == 3) ? GL_RGB : (channels == 1) ? GL_RED : GL_RGB;
	glTexImage2D(GL_TEXTURE_2D, 0, format, texw, texh, 0, format, GL_UNSIGNED_BYTE, filedata);
	glGenerateMipmap(GL_TEXTURE_2D);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

	stbi_image_free(filedata);
	return textureID;
}

struct tile
{
	float fx, fy, fz;
	float scalex, scaley, scalez;
	GLuint tex;
	void Floor()
	{
		glPushMatrix();
		glEnable(GL_TEXTURE_2D);
		glBindTexture(GL_TEXTURE_2D, tex);


		glTranslatef(fx, fy, fz);
		glScalef(scalex, scaley, scalez);
		glColor3f(1, 1, 1);
		glBegin(GL_QUADS);
		glNormal3f(0, 1, 0);
		glTexCoord2f(0, 0);
		glVertex3f(-1.0, 0, -1.0);
		glTexCoord2f(0, 1);
		glVertex3f(1.0, 0, -1.0);
		glTexCoord2f(1, 1);
		glVertex3f(1.0, 0, 1.0);

		glTexCoord2f(1, 0);
		glVertex3f(-1.0, 0, 1.0);
		glEnd();
		if (cubecollide(px, py, pz, fx - (scalex), fx + (scalex), fy - 0.1, fy + 3, fz - (scalez), fz + (scalez)))
		{
			std::cout << "floor is here\n";
			onobject = true;
			if (tex == texs[5])
			{
				vy += 2;
			}
		}

		glDisable(GL_TEXTURE_2D);
		glPopMatrix();
	}

};
std::vector<tile>tilez;

struct playermove
{
	bool up, down, left, right, upward, downward, lookleft, lookright, lookup, lookdown;
};
playermove move = { false, false, false, false,false,false,false,false,false,false };

struct model
{
	std::vector<tinyobj::real_t>vertix;
	std::vector<tinyobj::real_t>normals;
	GLuint vbos[2];
};
model coolBoy, hammer,sinkman,question,dino;
void OBJloader(model& M, std::string path)
{
	tinyobj::attrib_t atrib;
	std::vector<tinyobj::shape_t>shapes;
	std::vector<tinyobj::material_t>mats;

	bool retun = tinyobj::LoadObj(&atrib, &shapes, &mats, NULL, NULL, path.c_str());
	M.vertix.clear();
	M.normals.clear();
	for (const auto& shape : shapes)
	{
		for (const auto& index : shape.mesh.indices)
		{
			int vIdx = 3 * index.vertex_index;
			M.vertix.push_back(atrib.vertices[vIdx + 0]);
			M.vertix.push_back(atrib.vertices[vIdx + 1]);
			M.vertix.push_back(atrib.vertices[vIdx + 2]);
			if (index.normal_index >= 0)
			{
				int nIdx = 3 * index.normal_index;
				M.normals.push_back(atrib.normals[nIdx + 0]);
				M.normals.push_back(atrib.normals[nIdx + 1]);
				M.normals.push_back(atrib.normals[nIdx + 2]);
			}
			else
			{
				M.normals.push_back(0);
				M.normals.push_back(1);
				M.normals.push_back(0);
			}

		}
	}
	glGenBuffers(2, M.vbos);

	// Vertex buffer
	glBindBuffer(GL_ARRAY_BUFFER, M.vbos[0]);
	glBufferData(GL_ARRAY_BUFFER, M.vertix.size() * sizeof(float), M.vertix.data(), GL_STATIC_DRAW);

	// Normal buffer
	glBindBuffer(GL_ARRAY_BUFFER, M.vbos[1]);
	glBufferData(GL_ARRAY_BUFFER, M.normals.size() * sizeof(float), M.normals.data(), GL_STATIC_DRAW);
}
void OBJdrawer(model M, float x, float y, float z, float anglex,float angley,float anglez, float scalex,float scaley,float scalez)
{
	glPushMatrix();
	glEnable(GL_TEXTURE_2D);
	glEnableClientState(GL_VERTEX_ARRAY);
	glEnableClientState(GL_NORMAL_ARRAY);
	glTranslatef(x, y, z);
	glRotatef(angley, 0, 1, 0);
	glRotatef(anglex,1,0,0);
	glRotatef(anglez, 0, 0, 1);
	glScalef(scalex, scaley, scalez);
	glBindTexture(GL_TEXTURE_2D, texs[14]);
	glBindBuffer(GL_ARRAY_BUFFER, M.vbos[0]);
	glVertexPointer(3, GL_FLOAT, 0, 0);

	glBindBuffer(GL_ARRAY_BUFFER, M.vbos[1]);
	glNormalPointer(GL_FLOAT, 0, 0);

	glDrawArrays(GL_TRIANGLES, 0, M.vertix.size() / 3);

	glDisableClientState(GL_VERTEX_ARRAY);
	glDisableClientState(GL_NORMAL_ARRAY);
	glDisable(GL_TEXTURE_2D);
	glPopMatrix();
}

void Sprite(float sx, float sy, float sz, float scale, GLuint SpriteTex)
{
	glPushMatrix();

	glEnable(GL_TEXTURE_2D);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glBindTexture(GL_TEXTURE_2D, SpriteTex);

	glTranslatef(sx, sy, sz);
	glRotatef(pry, 0, 1, 0);
	glScalef(scale, scale, scale);
	glColor4f(1, 1, 1, 1);

	glBegin(GL_QUADS);
	glTexCoord2f(0, 0); glVertex3f(1, 1, 0);
	glTexCoord2f(1, 0); glVertex3f(-1, 1, 0);
	glTexCoord2f(1, 1); glVertex3f(-1, -1, 0);
	glTexCoord2f(0, 1); glVertex3f(1, -1, 0);
	glEnd();

	glDisable(GL_TEXTURE_2D);
	glPopMatrix();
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


		if (cubecollide(px, py, pz, wx - scalex, wx + scalex, wy - scaley, wy + scaley, wz - 0.7, wz + 0.7))
		{
			px = oldpx; pz = oldpz;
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

		if (cubecollide(px, py, pz, wx - 0.7, wx + 0.7, wy - scaley - 1, wy + scaley - 1, wz - scalez, wz + scalez))
		{
			px = oldpx; pz = oldpz;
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
	glTexCoord2f(1, 1); glVertex3f(1, 0, 1);
	glTexCoord2f(1, 0); glVertex3f(-1, 0, 1);
	glTexCoord2f(0, 0); glVertex3f(-1, 0, -1);
	glTexCoord2f(0, 1); glVertex3f(1, 0, -1);
	glEnd();
	if (cubecollide(px, py, pz, x - scalex, x + scalex, y - 0.2, y + 1.7, z - scalez, z + scalez))
	{
		onobject = true;
		py = oldpy;
	}
	glDisable(GL_TEXTURE_2D);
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

void Player()
{
	oldpx = px;
	oldpy = py;
	oldpz = pz;
	if (move.up == true)
	{
		px += cos((pry + 90) * rads) * speed;
		pz -= sin((pry + 90) * rads) * speed;
	}
	if (move.down == true)
	{
		px += cos((pry - 90) * rads) * speed;
		pz -= sin((pry - 90) * rads) * speed;
	}
	if (move.left == true)
	{
		px += cos((pry + 180) * rads) * speed;
		pz -= sin((pry + 180) * rads) * speed;
	}
	if (move.right == true)
	{
		px += cos((pry)*rads) * speed;
		pz -= sin((pry)*rads) * speed;
	}
	if (move.lookleft == true)
	{
		pry += 1;
	}
	if (move.lookright == true)
	{
		pry -= 1;
	}
	if (move.lookup == true)
	{
		prx += 1;
	}
	if (move.lookdown == true)
	{
		prx -= 1;
	}
	if (move.upward == true)
	{
		py += speed;
	}
	if (py < -12)
	{
		px = 0;
		py = 3;
		pz = 0;
	}
	py += vy;
	glRotatef(-prx, 1, 0, 0);
	glRotatef(-pry, 0, 1, 0);
	glTranslatef(-px, -py, -pz);
}
struct object
{
	bool active = true;
	std::string tag;
	glm::vec3 position;
	glm::vec3 rotation;
	glm::vec3 scale;
	float r, g, b, a;
	std::string type;

	model m;

	void objManager()
	{
		if (active == true)
		{
			if(ifdist(px,py,pz,position.x,position.y,position.z,16))
			if (type == "model")
			{
				glPushMatrix();
				glColor4f(r, g, b, a);
				OBJdrawer(m, position.x, position.y, position.z, rotation.x, rotation.y, rotation.z, scale.x, scale.y, scale.z);
				glPopMatrix();
			}
			if (type == "cube")
			{
				quadrant(position.x,position.y,position.z,scale.x,scale.y,scale.z,1);
			}
		}
	}
};
std::vector<object>objectz;

void keys1(unsigned char key, int, int)
{
	if (key == 'w')
	{
		move.up = true;
	}
	if (key == 's')
	{
		move.down = true;
	}
	if (key == 'a')
	{
		move.left = true;
	}
	if (key == 'd')
	{
		move.right = true;
	}
	if (key == 32)
		move.upward = true;
	switch (key)
	{
	case('0'):
	{
		placeObjectType = "model";
	}
	break;
	case('1'):
	{
		placeObjectType = "cube";
	}
	break;
	}
	glutPostRedisplay();
}
void special(int key, int, int)
{
	if (key == GLUT_KEY_UP)
	{
		move.lookup = true;
	}
	if (key == GLUT_KEY_DOWN)
	{
		move.lookdown = true;
	}
	if (key == GLUT_KEY_LEFT)
	{
		move.lookleft = true;
	}
	if (key == GLUT_KEY_RIGHT)
	{
		move.lookright = true;
	}
}
void notsospecial(int key, int, int)
{
	if (key == GLUT_KEY_UP)
	{
		move.lookup = false;
	}
	if (key == GLUT_KEY_DOWN)
	{
		move.lookdown = false;
	}
	if (key == GLUT_KEY_LEFT)
	{
		move.lookleft = false;
	}
	if (key == GLUT_KEY_RIGHT)
	{
		move.lookright = false;
	}
}
void keys2(unsigned char key, int, int)
{
	if (key == 'w')
	{
		move.up = false;
	}
	if (key == 's')
	{
		move.down = false;
	}
	if (key == 'a')
	{
		move.left = false;
	}
	if (key == 'd')
	{
		move.right = false;
	}
	if (key == 'e')
	{
		move.upward = false;
	}
	if (key == 'q')
	{
		move.downward = false;
	}
	if (key == 32)
		move.upward = false;
}
struct block
{
	int x, y, z;
	int tex=1; 
	float angle = 0;
	void blockDrawer()
	{ 
		if (ifdist(px, py, pz, x, y, z, 26))
		{
			glPushMatrix();
			glRotatef(angle, 0, 1, 0);
			quadrant(x, y, z, 1, 1, 1, tex);
			glPopMatrix();
		}
	}
};
std::vector<block>blockz;

void blockPlacer(float x,float y,float z,int radius,int numSegs)
{
	for (int i = 0; i < 300; i++)
	{
		float theta = radius * 3.14159 * i/ numSegs; 
		int bx = radius*cos(theta); 
		int bz = radius*sin(theta);
		blockz.push_back({bx,0,bz});
	}
}
void display()
{
	glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
	glLoadIdentity();
	Player();  
	static float cChange = 0;
	cChange += 3;
	glColor3f(sin(cChange*rads),cos(cChange*rads), cos(cChange*rads)*sin(cChange*rads)); 
	glutSolidTeapot(1); 
	for (auto& o : objectz)
		o.objManager();
	for (auto& b:blockz)
	{
		b.blockDrawer();
	}
	glutSwapBuffers();
}
void modelInit()
{
	//OBJloader(coolBoy,"C:/Users/joemama23x/comtex/coolboy.obj");
	OBJloader(sinkman,"C:/Users/joemama23x/comtex/sinkman.obj");
}
void Init()
{ 
	modelInit();
	glEnable(GL_DEPTH_TEST);
	GLfloat l0_diffuse[] = { 1,1,1,0 };
	GLfloat specular[] = { 0.1,0.1,0.1 };
	GLfloat shiny[] = { 128 };
	GLfloat ambeint[] = { 0.1,0.1,0.1 };
	glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
	glShadeModel(GL_SMOOTH);
	glEnable(GL_COLOR_MATERIAL);
	glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
	glLightfv(GL_LIGHT0, GL_SPECULAR, specular);
	glLightfv(GL_LIGHT0, GL_DIFFUSE, l0_diffuse);
	glLightfv(GL_LIGHT0, GL_AMBIENT, ambeint);
	glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, specular);
	glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, shiny);
	glEnable(GL_NORMALIZE);
	texs[1] = texload("C:/Users/joemama23x/comtex/digital.png"); 
}

void reshape(int w, int h)
{
	glViewport(0, 0, w, h);
	glMatrixMode(GL_PROJECTION);
	gluPerspective(70, w/h, 0.1, 10000);
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
}

void clock(int)
{
	glutPostRedisplay();
	if (onobject)
	{
		gravity = false;
		vy = 0;
	}
		if (!onobject)
			gravity = true;
	gravity = true; 
	if (gravity == true)
	{
		vy = -0.1; 
	}
	float pdx = px + cos((pry + 90 )* rads);
	float pdz = pz - sin((pry + 90) * rads);
	GLfloat pos[] = {pdx,py+25,pdz};
	glLightfv(GL_LIGHT0, GL_POSITION, pos); 
	static float timer = 0;
	timer += 0.1;  
	static int r = 3;
	if (timer > 7)
	{
		blockPlacer(73, 0, 3, r*3, 100);
		r = r + 1; 
		timer =0;
	} 
	if ((r*3) > 25)
	{ 
		blockz.clear();
		r = 3;
	}
	glutTimerFunc(10,clock,0); 
}
void mouseclick(int button,int state,int mx,int my)
{
	static float timmer = 0;
	static bool timerActive = false;
	if (timerActive == true)
		timmer += 1;
	if (timmer > 1)
	{
		timerActive = false;
		timmer = 0;
	}
		
	float pdx = px + cos((pry + 90) * rads)*2;
	float pdy = py + sin((prx)*rads);
	float pdz = pz - sin((pry + 90) * rads)*2;
	if (button == GLUT_LEFT)
	{
		if (timerActive == false)
		{
			objectz.push_back({ true,"sanctified",glm::vec3(pdx,pdy,pdz),glm::vec3(0,pry,0),glm::vec3(0.7,0.7,0.7),0.3,0.3,0.3,1,placeObjectType,sinkman }); 
			timerActive = true;
		}		
	} 
	glutPostRedisplay();
}
int main()
{
	glutInitDisplayMode(GLUT_DOUBLE | GLUT_DEPTH|GLUT_RGB); 
	glutInitWindowSize(400,400);
	glutInitWindowPosition(500, 100);
	glutCreateWindow("Praise GOD for he is merciful"); 
	glewInit();
	glutMouseFunc(mouseclick);
	glutDisplayFunc(display);
	glutReshapeFunc(reshape);
	glutSpecialFunc(special);
	glutSpecialUpFunc(notsospecial);
	glutKeyboardFunc(keys1);
	glutKeyboardUpFunc(keys2);
	glutTimerFunc(0, clock, 0);
	Init();
	glutMainLoop(); 
	return(0);
}
