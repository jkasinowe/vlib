#ifndef VMESH_H
#define VMESH_H
#include "vmem.h"
#ifdef __cplusplus
extern "C" {
#endif

#include "vfs.h"
#include "vlog.h"
#include "vstruct.h"
#include <stdint.h>
#include <stdlib.h>

// define VMESH_DEBUG to show debug info

struct VMESH_Vertex {
  float pos[3];
  float normal[3];
  float tex[2];
};

struct VMESH_Mesh {
  struct VMESH_Vertex *vertexList;
  u32 *indexList;
};

struct VMESH_Mesh VMESH_MeshFromObjNode(VFS_Node node,
                                        VMEM_Allocator allocator);

struct VMESH_Mesh VMESH_MeshFromObjSource(struct VST_StringView source,
                                          VMEM_Allocator allocator);

void VMESH_MeshDefaultDestroy(struct VMESH_Mesh mesh);

#ifdef VLIB_IMPLEMENTATION
#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define INDEX_SIZE (4)
#define KEY_SIZE = (INDEX_SIZE * INDEX_SIZE * INDEX_SIZE)
#define LOOKUP_TABLE_SIZE (KEY_SIZE * INDEX_SIZE);

typedef struct {
  u32 pos;
  u32 normal;
  u32 tex;
} Index;

void iVMESH_ParseSpace(char *source, u32 source_size, size_t *index) {
  while (*index < source_size && isspace(source[*index]) &&
         source[*index] != '\n') {
    (*index)++;
  }
}

void iVMESH_ParseSpaceAndNewline(char *source, u32 source_size,
                                 size_t *index) {
  while (*index < source_size && isspace(source[*index])) {
    (*index)++;
  }
}

u32 iVMESH_ParseInt(char *source, size_t source_size, size_t *index) {
  iVMESH_ParseSpace(source, source_size, index);
  char *end_ptr = NULL;
  u32 i = strtol(source + *index, &end_ptr, 10);
  *index = end_ptr - source;
  iVMESH_ParseSpace(source, source_size, index);
  return i;
}

float iVMESH_ParseFloat(char *source, size_t source_size, size_t *index) {
  iVMESH_ParseSpace(source, source_size, index);
  char *end_ptr = NULL;
  float f = strtof(source + *index, &end_ptr);
  *index = end_ptr - source;
  iVMESH_ParseSpace(source, source_size, index);
  return f;
}

enum iVMESH_InputType {
  IVMESH_INPUT_TYPE_EOF,
  IVMESH_INPUT_TYPE_VERTEX,
  IVMESH_INPUT_TYPE_NORMAL,
  IVMESH_INPUT_TYPE_TEXTURE,
  IVMESH_INPUT_TYPE_FACE,
  IVMESH_INPUT_TYPE_COMMENT,
};

enum iVMESH_InputType iVMESH_ParseInputType(struct VST_StringView line) {
  if (VST_StringViewStartsWithStr(line, "vn"))
    return IVMESH_INPUT_TYPE_NORMAL;

  if (VST_StringViewStartsWithStr(line, "vt"))
    return IVMESH_INPUT_TYPE_TEXTURE;

  if (VST_StringViewStartsWithStr(line, "v"))
    return IVMESH_INPUT_TYPE_VERTEX;

  if (VST_StringViewStartsWithStr(line, "f"))
    return IVMESH_INPUT_TYPE_FACE;

  if (VST_StringViewStartsWithStr(line, "o") ||
      VST_StringViewStartsWithStr(line, "model") ||
      VST_StringViewStartsWithStr(line, "#") ||
      VST_StringViewStartsWithStr(line, "s"))
    return IVMESH_INPUT_TYPE_COMMENT;

  VLOG_Error("Couldn't parse input type, offset %zu: %.*s", line.offset, (int)line.size, line.ptr);
  abort();
}

void iVMESH_CountVNTF(struct VST_StringView source, u32 *vert_count,
                      u32 *face_count, u32 *uv_count,
                      u32 *normal_count) {
  VLOG_Wait("Calculating vertex and index count");
  struct VST_StringView source_view = source;

  u32 lface_count = 0;
  u32 lvert_count = 0;
  u32 luv_count = 0;
  u32 lnormal_count = 0;

  struct VST_StringView end_of_line = VST_StringViewFromStr("\n");
  struct VST_StringView space = VST_StringViewFromStr(" ");
  struct VST_StringView tab = VST_StringViewFromStr("\t");

  usize line_count = VST_StringViewSplitByCount(source_view, end_of_line);
  for (usize i = 0; i < line_count; i++) {
    struct VST_StringView line =
        VST_StringViewShiftBy(&source_view, end_of_line);

    switch (iVMESH_ParseInputType(line)) {
    case IVMESH_INPUT_TYPE_EOF:
      break;
    case IVMESH_INPUT_TYPE_FACE:
      lface_count += 1;
      break;
    case IVMESH_INPUT_TYPE_NORMAL:
      lnormal_count += 1;
      break;
    case IVMESH_INPUT_TYPE_TEXTURE:
      luv_count += 1;
      break;
    case IVMESH_INPUT_TYPE_VERTEX:
      lvert_count += 1;
      break;
    default:
      break;
    }
  }
  *face_count = lface_count;
  *normal_count = lnormal_count;
  *uv_count = luv_count;
  *vert_count = lvert_count;
  VLOG_Ok("Vertex and index count calculated");
}

Index *iVMESH_ParseObjIndices(struct VST_StringView source, float **positions,
                              float **normals, float **uvs) {

  Index *indices = NULL;

  VLOG_Wait("Gettting vertices");
  fflush(stdout);

  *positions = NULL;
  *normals = NULL;
  *uvs = NULL;

  struct VST_StringView end_of_line = VST_StringViewFromStr("\n");
  struct VST_StringView space = VST_StringViewFromStr(" ");
  struct VST_StringView tab = VST_StringViewFromStr("\t");
  struct VST_StringView slash = VST_StringViewFromStr("/");

  struct VST_StringView *lines = VST_StringViewSplitByList(source, end_of_line);

  for (usize l = 0; l < VST_ListLength(lines) - 1; l++) {
    struct VST_StringView line = lines[l];
    struct VST_StringView type_view = VST_StringViewShiftBy(&line, space);

    enum iVMESH_InputType type = iVMESH_ParseInputType(type_view);
    switch (type) {
    case IVMESH_INPUT_TYPE_COMMENT:
      break;
    case IVMESH_INPUT_TYPE_VERTEX: {
      struct VST_StringView *floats = VST_StringViewSplitByList(line, space);
      if (VST_ListLength(floats) != 3) {
        VLOG_Error("%zu: Too many position dimensions, %zu", l,
                   VST_ListLength(floats));
      }

      for (usize i = 0; i < 3; i++) {
        VST_ListPush(*positions, VST_StringViewParseFloat(floats[i], 0, NULL));
      }

      VST_ListFree(floats);
      break;
    }
    case IVMESH_INPUT_TYPE_NORMAL: {
      struct VST_StringView *floats = VST_StringViewSplitByList(line, space);
      if (VST_ListLength(floats) != 3) {
        VLOG_Error("%zu: Too many normal dimensions, %zu", l,
                   VST_ListLength(floats));
      }

      for (usize i = 0; i < 3; i++) {
        VST_ListPush(*normals, VST_StringViewParseFloat(floats[i], 0, NULL));
      }
      VST_ListFree(floats);      
      break;
    }
    case IVMESH_INPUT_TYPE_TEXTURE: {
      struct VST_StringView *floats = VST_StringViewSplitByList(line, space);
      if (VST_ListLength(floats) != 2) {
        VLOG_Error("%zu: Too many uv dimensions, %zu", l, VST_ListLength(floats));
      }

      for (usize i = 0; i < 2; i++) {
        VST_ListPush(*uvs, VST_StringViewParseFloat(floats[i], 0, NULL));
      }
      VST_ListFree(floats);      
      break;
    }
    case IVMESH_INPUT_TYPE_FACE: {
      struct VST_StringView *index_triplets =
          VST_StringViewSplitByList(line, space);
      if (VST_ListLength(index_triplets) != 3) {
        VLOG_Error("%zu: Too many face vertices, %zu", l,
                   VST_ListLength(index_triplets));
      }


      for (usize i = 0; i < 3; i++) {
        Index index = {0};
        struct VST_StringView vertex_index =
            VST_StringViewShiftBy(&index_triplets[i], slash);
        index.pos = VST_StringViewParseInt(vertex_index, 0, NULL);

        struct VST_StringView uv_index =
            VST_StringViewShiftBy(&index_triplets[i], slash);
        index.tex = VST_StringViewParseInt(uv_index, 0, NULL);

        struct VST_StringView normal_index = index_triplets[i];
        index.normal = VST_StringViewParseInt(normal_index, 0, NULL);
        
        VST_ListPush(indices, index);
      }
      VST_ListFree(index_triplets);      
    }
    default:
      break;
    }
  }
  VST_ListFree(lines);

  return indices;
}

// TODO: there's something wrong with index counting
// probably gotta start from 1 instead of 0
u32 iVMESH_TableFind(Index *table, Index *index, u32 face_count) {
  for (usize i = 0; i < face_count * 3; i++) {
    if (table[i].normal == 0xFCFCFCFC && table[i].pos == 0xFCFCFCFC &&
        table[i].tex == 0xFCFCFCFC) {

      table[i].normal = index->normal;
      table[i].pos = index->pos;
      table[i].tex = index->tex;

      return i;
    }

    if (table[i].normal == index->normal && table[i].pos == index->pos &&
        table[i].tex == index->tex) {
      return i;
    }
  }  
  VLOG_Error("Found invalid table entry");
  abort();
  return 0;
}

struct VMESH_Mesh VMESH_MeshFromObjNode(VFS_Node node,
                                        VMEM_Allocator allocator) {
  VST_String source = VFS_NodeStringGet(node);
  struct VMESH_Mesh mesh =
      VMESH_MeshFromObjSource(VST_StringViewFromString(source), allocator);
  VST_StringsDestroy(source, (VST_String)-1);
  return mesh;
}

struct VMESH_Mesh VMESH_MeshFromObjSource(struct VST_StringView source,
                                          VMEM_Allocator allocator) {
  struct VMESH_Mesh mesh = {0};


  float *positions, *normals, *uvs;

  Index *indices = iVMESH_ParseObjIndices(source, &positions, &normals,
                                          &uvs); // get indices

  u32 vert_count = VST_ListCount(positions);
  u32 face_count = VST_ListCount(indices) / 3;  
  u32 uv_count = VST_ListCount(uvs);
  u32 normal_count = VST_ListCount(normals);

  Index *lookup_table = NULL;
  VST_ListPreallocate(lookup_table, face_count * 3 * sizeof(Index));
  memset(lookup_table, 0xFC, face_count * 3 * sizeof(Index));
  u32 *mesh_indices = NULL;
  VST_ListPreallocate(mesh_indices, face_count * 3 * sizeof(u32));
  memset(mesh_indices, 0xFC, face_count * 3 * sizeof(u32));

  for (size_t i = 0; i < face_count * 3; i++) {
    VST_ListPush(mesh_indices,
                 iVMESH_TableFind(lookup_table, indices + i, face_count));
    if (mesh_indices[i] == 0);
    // real indices map from indices triplets to just vertices
  }

  u32 out_vertex_count = VST_ListLength(mesh_indices);

  struct VMESH_Vertex *vertices = NULL;
  VST_ListPreallocate(vertices, face_count * 3 * sizeof(struct VMESH_Vertex));
  VLOG_Wait("Recalculating vertices");
  fflush(stdout);

  for (size_t i = 0; i < face_count * 3; i++) {
    struct VMESH_Vertex vertex = {0};    
    u32 j = mesh_indices[i];
    u32 p = lookup_table[j].pos - 1;
    u32 n = lookup_table[j].normal - 1;
    u32 t = lookup_table[j].tex - 1;


    vertex.pos[0] = positions[3 * p + 0];
    vertex.pos[1] = positions[3 * p + 1];
    vertex.pos[2] = positions[3 * p + 2];

    vertex.normal[0] = normals[3 * n + 0];
    vertex.normal[1] = normals[3 * n + 1];
    vertex.normal[2] = normals[3 * n + 2];
    if (uv_count) {
      vertex.tex[0] = uvs[2 * t + 0];
      vertex.tex[1] = uvs[2 * t + 1];
    }
    VST_ListPush(vertices, vertex);
  }
  VLOG_Ok("Vertices recalculated");

  mesh.vertexList = vertices;
  mesh.indexList = mesh_indices;
  VLOG_Info("%zu vertices", VST_ListLength(mesh.vertexList));
  VLOG_Info("%zu indices",
            VST_ListLength(mesh.indexList));  

  VLOG_Wait("Tidying up");
  fflush(stdout);
  VST_ListFree(lookup_table);
  VST_ListFree(indices);
  VST_ListFree(positions);
  if (normal_count) {
    VST_ListFree(normals);
  }
  if (uv_count) {
    VST_ListFree(uvs);
  }
  VLOG_Ok("Tidied up");
  return mesh;
}

void VMESH_MeshDefaultDestroy(struct VMESH_Mesh mesh) {
  VST_ListFree(mesh.indexList);
  VST_ListFree(mesh.vertexList);
}

#endif
#ifdef __cplusplus
}
#endif
#endif
