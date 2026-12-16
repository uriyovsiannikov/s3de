#pragma once
#include "../core/editor.h"
typedef struct { float x,y; } Pixel;
bool project(Editor *,Vec3,Pixel *);
Vec3 view_ray(Editor *,int,int);
Vec3 handle_axis(Editor *,unsigned,int);
Vec3 pivot(Editor *,unsigned);
void handles(Editor *,UI *);
int pick_axis(Editor *,int,int);
unsigned pick_object(Editor *,int,int);
void drag_axis(Editor *,int,int);
void move_camera(Editor *,float);
void terrain_brush(Editor *,int,int,bool);
void nav_overlay(Editor *);
Area marquee(Editor *,int,int);
void select_region(Editor *,Area,bool);
