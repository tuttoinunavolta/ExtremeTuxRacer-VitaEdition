/* --------------------------------------------------------------------
EXTREME TUXRACER

Copyright (C) 1999-2001 Jasmin F. Patry (Tuxracer)
Copyright (C) 2010 Extreme Tuxracer Team

This program is free software; you can redistribute it and/or
modify it under the terms of the GNU General Public License
as published by the Free Software Foundation; either version 2
of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.
---------------------------------------------------------------------*/

#include <map>
#include <vector>
#include <math.h>
#include "textures.h"
#include "course_render.h"
#include "course.h"
#include "ogl.h"
#include "quadtree.h"
#include "particles.h"
#include "env.h"
#include "game_ctrl.h"

static const bool clip_course = true;

// --------------------------------------------------------------------	
//							render course
// --------------------------------------------------------------------	
void RenderCourse () {
    set_gl_options (COURSE);
    glTexEnvf (GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    set_material (colWhite, colBlack, 1.0);

    CControl *ctrl = Players.GetCtrl (g_game.player_id);
    UpdateQuadtree (ctrl->viewpos, param.course_detail_level);
    RenderQuadtree ();
}

// --------------------------------------------------------------------
//				DrawTrees
// --------------------------------------------------------------------
#ifdef __vita__
struct TBatch { std::vector<GLfloat> vtx, tex, nml; };

static void AddQuad (TBatch &b, const GLfloat q[12], const TVector3 &n) {
	static const int order[6] = {0, 1, 2, 0, 2, 3};
	static const GLfloat uv[8] = {0,0, 1,0, 1,1, 0,1};
	for (int k = 0; k < 6; k++) {
		int i = order[k];
		b.vtx.insert (b.vtx.end(), q + i*3, q + i*3 + 3);
		b.tex.insert (b.tex.end(), uv + i*2, uv + i*2 + 2);
		b.nml.push_back (n.x);
		b.nml.push_back (n.y);
		b.nml.push_back (n.z);
	}
}

void DrawTrees() {
	static std::map<int, TBatch> batches;	/* la memoria viene riusata */
	TObjectType *object_types = Course.ObjTypes;
	CControl *ctrl = Players.GetCtrl (g_game.player_id);
	double fwd = param.forward_clip_distance;
	double bwd = param.backward_clip_distance;
	/* stessa rotazione di 1 grado usata dall'originale */
	float c = param.perf_level > 1 ? cosf (0.0174533f) : 1.0f;
	float sn = param.perf_level > 1 ? sinf (0.0174533f) : 0.0f;
	std::map<int, TBatch>::iterator it;
	for (it = batches.begin(); it != batches.end(); ++it) {
		it->second.vtx.clear(); it->second.tex.clear(); it->second.nml.clear();
	}

	for (int i = 0; i < (int)Course.numColl; i++) {
		TCollidable &t = Course.CollArr[i];
		if (clip_course) {
			if (ctrl->viewpos.z - t.pt.z > fwd) continue;
			if (t.pt.z - ctrl->viewpos.z > bwd) continue;
		}
		float r = t.diam / 2.0, h = t.height;
		float x = t.pt.x, y = t.pt.y, z = t.pt.z;
		float ax = r * c, az = -r * sn;		/* asse x ruotato */
		float bx = r * sn, bz = r * c;		/* asse z ruotato */
		const GLfloat q1[12] = {x-ax, y, z-az,  x+ax, y, z+az,  x+ax, y+h, z+az,  x-ax, y+h, z-az};
		const GLfloat q2[12] = {x-bx, y, z-bz,  x+bx, y, z+bz,  x+bx, y+h, z+bz,  x-bx, y+h, z-bz};
		TVector3 n = MakeVector (sn, 0, c);
		TBatch &b = batches[t.tree_type];
		AddQuad (b, q1, n);
		AddQuad (b, q2, n);
	}

	for (int i = 0; i < (int)Course.numNocoll; i++) {
		TItem &it2 = Course.NocollArr[i];
		if (it2.collectable == 0 || it2.drawable == false) continue;
		if (clip_course) {
			if (ctrl->viewpos.z - it2.pt.z > fwd) continue;
			if (it2.pt.z - ctrl->viewpos.z > bwd) continue;
		}
		float r = it2.diam / 2, h = it2.height;
		TVector3 normal;
		if (object_types[it2.item_type].use_normal) {
			normal = object_types[it2.item_type].normal;
		} else {
			normal = SubtractVectors (ctrl->viewpos, it2.pt);
			NormVector (&normal);
		}
		TVector3 lit = normal;
		normal.y = 0.0;
		NormVector (&normal);
		float x = it2.pt.x, y = it2.pt.y, z = it2.pt.z;
		float dx = r * normal.z, dz = r * normal.x;
		const GLfloat q[12] = {x-dx, y, z+dz,  x+dx, y, z-dz,  x+dx, y+h, z-dz,  x-dx, y+h, z+dz};
		AddQuad (batches[it2.item_type], q, lit);
	}

	set_gl_options (TREES);
	glTexEnvf (GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
	set_material (colWhite, colBlack, 1.0);
	glEnableClientState (GL_VERTEX_ARRAY);
	glEnableClientState (GL_TEXTURE_COORD_ARRAY);
	glEnableClientState (GL_NORMAL_ARRAY);
	for (it = batches.begin(); it != batches.end(); ++it) {
		TBatch &b = it->second;
		if (b.vtx.empty()) continue;
		glBindTexture (GL_TEXTURE_2D, object_types[it->first].texid);
		glVertexPointer (3, GL_FLOAT, 0, &b.vtx[0]);
		glTexCoordPointer (2, GL_FLOAT, 0, &b.tex[0]);
		glNormalPointer (GL_FLOAT, 0, &b.nml[0]);
		glDrawArrays (GL_TRIANGLES, 0, b.vtx.size() / 3);
	}
	glDisableClientState (GL_NORMAL_ARRAY);
	glDisableClientState (GL_TEXTURE_COORD_ARRAY);
	glDisableClientState (GL_VERTEX_ARRAY);
}
#else
void DrawTrees() {
    TCollidable	*treeLocs;
    int       	numTrees;
    TItem    	*itemLocs;
    int       	numItems;
    double  	treeRadius;
    double  	treeHeight;
    int       	i;
    TVector3  	normal;
    double  	fwd_clip_limit, bwd_clip_limit;
    double	fwd_tree_detail_limit;
    int		tree_type = -1;
    double  	itemRadius;
    double  	itemHeight;
    int       	item_type = -1;
	TObjectType	*object_types = Course.ObjTypes;
	CControl *ctrl = Players.GetCtrl (g_game.player_id);

	set_gl_options (TREES); 

    fwd_clip_limit = param.forward_clip_distance;
    bwd_clip_limit = param.backward_clip_distance;
    fwd_tree_detail_limit = param.tree_detail_distance;

    glTexEnvf (GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    set_material (colWhite, colBlack, 1.0);

    const GLfloat tex[] = {
	0,0,  1,0,  1,1,  0,1
    };

    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);

//	-------------- trees ------------------------
    treeLocs = Course.CollArr;
    numTrees = Course.numColl;

    for (i = 0; i< numTrees; i++) {
	if (clip_course) {
		if (ctrl->viewpos.z - treeLocs[i].pt.z > fwd_clip_limit) continue;
		if (treeLocs[i].pt.z - ctrl->viewpos.z > bwd_clip_limit) continue;
	}

	if (treeLocs[i].tree_type != tree_type) {
		tree_type = treeLocs[i].tree_type;
		glBindTexture (GL_TEXTURE_2D, object_types[tree_type].texid);
	}

	glPushMatrix();
        	glTranslatef (treeLocs[i].pt.x, treeLocs[i].pt.y, treeLocs[i].pt.z);
		if (param.perf_level > 1) glRotatef (1, 0, 1, 0);

        	treeRadius = treeLocs[i].diam / 2.0;
        	treeHeight = treeLocs[i].height;
		normal = MakeVector (0, 0, 1);

		// slower but better method of setting the normals
/*		normal = SubtractVectors (ctrl->viewpos, treeLocs[i].pt);
		NormVector (&normal); */
		glNormal3f (normal.x, normal.y, normal.z);

		const GLfloat vtx1[] = {
			-treeRadius, 0.0, 0.0,
			+treeRadius, 0.0, 0.0,
			+treeRadius, treeHeight, 0.0,
			-treeRadius, treeHeight, 0.0
		};
		const GLfloat vtx2[] = {
			0.0, 0.0, -treeRadius,
			0.0, 0.0, +treeRadius,
			0.0, treeHeight, +treeRadius,
			0.0, treeHeight, -treeRadius
		};

		glVertexPointer(3, GL_FLOAT, 0, vtx1);
		glTexCoordPointer(2, GL_FLOAT, 0, tex);
		glDrawArrays(GL_TRIANGLE_FAN, 0, 4);

//		if  (!clip_course || ctrl->viewpos.z - treeLocs[i].pt.z < fwd_tree_detail_limit) {
			glVertexPointer(3, GL_FLOAT, 0, vtx2);
			glTexCoordPointer(2, GL_FLOAT, 0, tex);
			glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
//		}
	glPopMatrix();
    }
	
//  items -----------------------------
    itemLocs = Course.NocollArr;
    numItems = Course.numNocoll;

    for (i = 0; i< numItems; i++) {
		if (itemLocs[i].collectable == 0 || itemLocs[i].drawable == false) continue;
		if (clip_course) {
		    if (ctrl->viewpos.z - itemLocs[i].pt.z > fwd_clip_limit) continue;
		    if (itemLocs[i].pt.z - ctrl->viewpos.z > bwd_clip_limit) continue;
		}
	
		if (itemLocs[i].item_type != item_type) {
		    item_type = itemLocs[i].item_type;
		    glBindTexture (GL_TEXTURE_2D, object_types[item_type].texid);
		}

		itemRadius = itemLocs[i].diam / 2;
		itemHeight = itemLocs[i].height;

		if (object_types[item_type].use_normal) {
			normal = object_types[item_type].normal;
		} else {
//			normal = MakeVector (0, 0, 1);
			normal = SubtractVectors (ctrl->viewpos, itemLocs[i].pt);
			NormVector (&normal);
		}

		glNormal3f (normal.x, normal.y, normal.z);
		normal.y = 0.0;
		NormVector (&normal);

		const GLfloat vtx[] = {
			itemLocs[i].pt.x-itemRadius*normal.z, itemLocs[i].pt.y, itemLocs[i].pt.z+itemRadius*normal.x,
			itemLocs[i].pt.x+itemRadius*normal.z, itemLocs[i].pt.y, itemLocs[i].pt.z-itemRadius*normal.x,
			itemLocs[i].pt.x+itemRadius*normal.z, itemLocs[i].pt.y+itemHeight, itemLocs[i].pt.z-itemRadius*normal.x,
			itemLocs[i].pt.x-itemRadius*normal.z, itemLocs[i].pt.y+itemHeight, itemLocs[i].pt.z+itemRadius*normal.x
		};

		glVertexPointer(3, GL_FLOAT, 0, vtx);
		glTexCoordPointer(2, GL_FLOAT, 0, tex);
		glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
    } 

    glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    glDisableClientState(GL_VERTEX_ARRAY);
}
#endif
