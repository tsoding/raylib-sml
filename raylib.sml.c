#include <stdlib.h>
#include <string.h>
#include "mlvalues.h"
#include "alloc.h"
#include "memory.h"
#include "raylib.h"

static inline value Val_string(const char *s)
{
    int len = strlen(s);
    value res = alloc_string(len);
    bcopy(s, &Byte(res, 0), len);
    return res;
}

static inline value Val_color(Color c)
{
    /* Unsigned on purpose: a mosml int is 63-bit, so 0xFF3020E0 round-trips as
       the same positive literal the caller wrote instead of coming back negative. */
    return Val_int(*(unsigned int*)&c);
}

/* Not named Color_val: mosml's gc.h already defines that as a macro for reading
   a heap block's GC colour, and Is_white_val() and friends expand to it. */
static inline Color Color_of_value(value v)
{
    int c = Int_val(v);
    return *(Color*)&c;
}

static inline value Val_double(double x)
{
    value res = alloc_string(8);
    Store_double_val(res, x);
    return res;
}

/* Opaque structs travel as raw bytes in a no-scan block. Abstract_tag keeps the
   GC from walking the payload, which would otherwise look like garbage pointers. */
static inline value Val_opaque(const void *src, size_t n)
{
    value b = alloc((n + sizeof(value) - 1) / sizeof(value), Abstract_tag);
    memcpy(Bp_val(b), src, n);
    return b;
}

/* Raw addresses for buffers raylib allocates and expects back verbatim. Copying
   them into SML values would make the matching Unload* call impossible. */
static inline value Val_ptr(const void *p)
{
    value b = alloc(1, Abstract_tag);
    *(const void **)Bp_val(b) = p;
    return b;
}

#define Ptr_val(v) (*(void **)Bp_val(v))

static inline Vector2 Vector2_val(value v)
{
    Vector2 r;
    r.x = (float)Double_val(Field(v, 0));
    r.y = (float)Double_val(Field(v, 1));
    return r;
}

static inline value Val_Vector2(Vector2 s)
{
    value res;
    Push_roots(r, 2);
    r[0] = copy_double(s.x);
    r[1] = copy_double(s.y);
    res = alloc_tuple(2);
    Field(res, 0) = r[0];
    Field(res, 1) = r[1];
    Pop_roots();
    return res;
}

static inline Vector2 *PtrVector2_val(value v) { return (Vector2 *)Ptr_val(v); }
static inline value Val_PtrVector2(Vector2 *p) { return Val_ptr(p); }
value raylib_PtrVector2_isNull(value p) { return Val_bool(Ptr_val(p) == NULL); }
value raylib_PtrVector2_get(value p, value i) { return Val_Vector2(((Vector2 *)Ptr_val(p))[Int_val(i)]); }

static inline Vector3 Vector3_val(value v)
{
    Vector3 r;
    r.x = (float)Double_val(Field(v, 0));
    r.y = (float)Double_val(Field(v, 1));
    r.z = (float)Double_val(Field(v, 2));
    return r;
}

static inline value Val_Vector3(Vector3 s)
{
    value res;
    Push_roots(r, 3);
    r[0] = copy_double(s.x);
    r[1] = copy_double(s.y);
    r[2] = copy_double(s.z);
    res = alloc_tuple(3);
    Field(res, 0) = r[0];
    Field(res, 1) = r[1];
    Field(res, 2) = r[2];
    Pop_roots();
    return res;
}

static inline Vector3 *PtrVector3_val(value v) { return (Vector3 *)Ptr_val(v); }
static inline value Val_PtrVector3(Vector3 *p) { return Val_ptr(p); }
value raylib_PtrVector3_isNull(value p) { return Val_bool(Ptr_val(p) == NULL); }
value raylib_PtrVector3_get(value p, value i) { return Val_Vector3(((Vector3 *)Ptr_val(p))[Int_val(i)]); }

static inline Vector4 Vector4_val(value v)
{
    Vector4 r;
    r.x = (float)Double_val(Field(v, 0));
    r.y = (float)Double_val(Field(v, 1));
    r.z = (float)Double_val(Field(v, 2));
    r.w = (float)Double_val(Field(v, 3));
    return r;
}

static inline value Val_Vector4(Vector4 s)
{
    value res;
    Push_roots(r, 4);
    r[0] = copy_double(s.x);
    r[1] = copy_double(s.y);
    r[2] = copy_double(s.z);
    r[3] = copy_double(s.w);
    res = alloc_tuple(4);
    Field(res, 0) = r[0];
    Field(res, 1) = r[1];
    Field(res, 2) = r[2];
    Field(res, 3) = r[3];
    Pop_roots();
    return res;
}

static inline Vector4 *PtrVector4_val(value v) { return (Vector4 *)Ptr_val(v); }
static inline value Val_PtrVector4(Vector4 *p) { return Val_ptr(p); }
value raylib_PtrVector4_isNull(value p) { return Val_bool(Ptr_val(p) == NULL); }
value raylib_PtrVector4_get(value p, value i) { return Val_Vector4(((Vector4 *)Ptr_val(p))[Int_val(i)]); }

static inline Matrix Matrix_val(value v)
{
    Matrix r;
    r.m0 = (float)Double_val(Field(v, 0));
    r.m4 = (float)Double_val(Field(v, 1));
    r.m8 = (float)Double_val(Field(v, 2));
    r.m12 = (float)Double_val(Field(v, 3));
    r.m1 = (float)Double_val(Field(v, 4));
    r.m5 = (float)Double_val(Field(v, 5));
    r.m9 = (float)Double_val(Field(v, 6));
    r.m13 = (float)Double_val(Field(v, 7));
    r.m2 = (float)Double_val(Field(v, 8));
    r.m6 = (float)Double_val(Field(v, 9));
    r.m10 = (float)Double_val(Field(v, 10));
    r.m14 = (float)Double_val(Field(v, 11));
    r.m3 = (float)Double_val(Field(v, 12));
    r.m7 = (float)Double_val(Field(v, 13));
    r.m11 = (float)Double_val(Field(v, 14));
    r.m15 = (float)Double_val(Field(v, 15));
    return r;
}

static inline value Val_Matrix(Matrix s)
{
    value res;
    Push_roots(r, 16);
    r[0] = copy_double(s.m0);
    r[1] = copy_double(s.m4);
    r[2] = copy_double(s.m8);
    r[3] = copy_double(s.m12);
    r[4] = copy_double(s.m1);
    r[5] = copy_double(s.m5);
    r[6] = copy_double(s.m9);
    r[7] = copy_double(s.m13);
    r[8] = copy_double(s.m2);
    r[9] = copy_double(s.m6);
    r[10] = copy_double(s.m10);
    r[11] = copy_double(s.m14);
    r[12] = copy_double(s.m3);
    r[13] = copy_double(s.m7);
    r[14] = copy_double(s.m11);
    r[15] = copy_double(s.m15);
    res = alloc_tuple(16);
    Field(res, 0) = r[0];
    Field(res, 1) = r[1];
    Field(res, 2) = r[2];
    Field(res, 3) = r[3];
    Field(res, 4) = r[4];
    Field(res, 5) = r[5];
    Field(res, 6) = r[6];
    Field(res, 7) = r[7];
    Field(res, 8) = r[8];
    Field(res, 9) = r[9];
    Field(res, 10) = r[10];
    Field(res, 11) = r[11];
    Field(res, 12) = r[12];
    Field(res, 13) = r[13];
    Field(res, 14) = r[14];
    Field(res, 15) = r[15];
    Pop_roots();
    return res;
}

static inline Matrix *PtrMatrix_val(value v) { return (Matrix *)Ptr_val(v); }
static inline value Val_PtrMatrix(Matrix *p) { return Val_ptr(p); }
value raylib_PtrMatrix_isNull(value p) { return Val_bool(Ptr_val(p) == NULL); }
value raylib_PtrMatrix_get(value p, value i) { return Val_Matrix(((Matrix *)Ptr_val(p))[Int_val(i)]); }

static inline Rectangle Rectangle_val(value v)
{
    Rectangle r;
    r.x = (float)Double_val(Field(v, 0));
    r.y = (float)Double_val(Field(v, 1));
    r.width = (float)Double_val(Field(v, 2));
    r.height = (float)Double_val(Field(v, 3));
    return r;
}

static inline value Val_Rectangle(Rectangle s)
{
    value res;
    Push_roots(r, 4);
    r[0] = copy_double(s.x);
    r[1] = copy_double(s.y);
    r[2] = copy_double(s.width);
    r[3] = copy_double(s.height);
    res = alloc_tuple(4);
    Field(res, 0) = r[0];
    Field(res, 1) = r[1];
    Field(res, 2) = r[2];
    Field(res, 3) = r[3];
    Pop_roots();
    return res;
}

static inline Rectangle *PtrRectangle_val(value v) { return (Rectangle *)Ptr_val(v); }
static inline value Val_PtrRectangle(Rectangle *p) { return Val_ptr(p); }
value raylib_PtrRectangle_isNull(value p) { return Val_bool(Ptr_val(p) == NULL); }
value raylib_PtrRectangle_get(value p, value i) { return Val_Rectangle(((Rectangle *)Ptr_val(p))[Int_val(i)]); }

static inline Image Image_val(value v)
{
    Image r;
    memcpy(&r, Bp_val(v), sizeof r);
    return r;
}

static inline value Val_Image(Image s)
{
    return Val_opaque(&s, sizeof s);
}

static inline Image *PtrImage_val(value v) { return (Image *)Ptr_val(v); }
static inline value Val_PtrImage(Image *p) { return Val_ptr(p); }
value raylib_PtrImage_isNull(value p) { return Val_bool(Ptr_val(p) == NULL); }
value raylib_PtrImage_get(value p, value i) { return Val_Image(((Image *)Ptr_val(p))[Int_val(i)]); }

static inline Texture Texture_val(value v)
{
    Texture r;
    r.id = (unsigned int)Int_val(Field(v, 0));
    r.width = (int)Int_val(Field(v, 1));
    r.height = (int)Int_val(Field(v, 2));
    r.mipmaps = (int)Int_val(Field(v, 3));
    r.format = (int)Int_val(Field(v, 4));
    return r;
}

static inline value Val_Texture(Texture s)
{
    value res;
    Push_roots(r, 5);
    r[0] = Val_int(s.id);
    r[1] = Val_int(s.width);
    r[2] = Val_int(s.height);
    r[3] = Val_int(s.mipmaps);
    r[4] = Val_int(s.format);
    res = alloc_tuple(5);
    Field(res, 0) = r[0];
    Field(res, 1) = r[1];
    Field(res, 2) = r[2];
    Field(res, 3) = r[3];
    Field(res, 4) = r[4];
    Pop_roots();
    return res;
}

static inline Texture *PtrTexture_val(value v) { return (Texture *)Ptr_val(v); }
static inline value Val_PtrTexture(Texture *p) { return Val_ptr(p); }
value raylib_PtrTexture_isNull(value p) { return Val_bool(Ptr_val(p) == NULL); }
value raylib_PtrTexture_get(value p, value i) { return Val_Texture(((Texture *)Ptr_val(p))[Int_val(i)]); }

static inline RenderTexture RenderTexture_val(value v)
{
    RenderTexture r;
    r.id = (unsigned int)Int_val(Field(v, 0));
    r.texture = Texture_val(Field(v, 1));
    r.depth = Texture_val(Field(v, 2));
    return r;
}

static inline value Val_RenderTexture(RenderTexture s)
{
    value res;
    Push_roots(r, 3);
    r[0] = Val_int(s.id);
    r[1] = Val_Texture(s.texture);
    r[2] = Val_Texture(s.depth);
    res = alloc_tuple(3);
    Field(res, 0) = r[0];
    Field(res, 1) = r[1];
    Field(res, 2) = r[2];
    Pop_roots();
    return res;
}

static inline RenderTexture *PtrRenderTexture_val(value v) { return (RenderTexture *)Ptr_val(v); }
static inline value Val_PtrRenderTexture(RenderTexture *p) { return Val_ptr(p); }
value raylib_PtrRenderTexture_isNull(value p) { return Val_bool(Ptr_val(p) == NULL); }
value raylib_PtrRenderTexture_get(value p, value i) { return Val_RenderTexture(((RenderTexture *)Ptr_val(p))[Int_val(i)]); }

static inline NPatchInfo NPatchInfo_val(value v)
{
    NPatchInfo r;
    r.source = Rectangle_val(Field(v, 0));
    r.left = (int)Int_val(Field(v, 1));
    r.top = (int)Int_val(Field(v, 2));
    r.right = (int)Int_val(Field(v, 3));
    r.bottom = (int)Int_val(Field(v, 4));
    r.layout = (int)Int_val(Field(v, 5));
    return r;
}

static inline value Val_NPatchInfo(NPatchInfo s)
{
    value res;
    Push_roots(r, 6);
    r[0] = Val_Rectangle(s.source);
    r[1] = Val_int(s.left);
    r[2] = Val_int(s.top);
    r[3] = Val_int(s.right);
    r[4] = Val_int(s.bottom);
    r[5] = Val_int(s.layout);
    res = alloc_tuple(6);
    Field(res, 0) = r[0];
    Field(res, 1) = r[1];
    Field(res, 2) = r[2];
    Field(res, 3) = r[3];
    Field(res, 4) = r[4];
    Field(res, 5) = r[5];
    Pop_roots();
    return res;
}

static inline NPatchInfo *PtrNPatchInfo_val(value v) { return (NPatchInfo *)Ptr_val(v); }
static inline value Val_PtrNPatchInfo(NPatchInfo *p) { return Val_ptr(p); }
value raylib_PtrNPatchInfo_isNull(value p) { return Val_bool(Ptr_val(p) == NULL); }
value raylib_PtrNPatchInfo_get(value p, value i) { return Val_NPatchInfo(((NPatchInfo *)Ptr_val(p))[Int_val(i)]); }

static inline GlyphInfo GlyphInfo_val(value v)
{
    GlyphInfo r;
    memcpy(&r, Bp_val(v), sizeof r);
    return r;
}

static inline value Val_GlyphInfo(GlyphInfo s)
{
    return Val_opaque(&s, sizeof s);
}

static inline GlyphInfo *PtrGlyphInfo_val(value v) { return (GlyphInfo *)Ptr_val(v); }
static inline value Val_PtrGlyphInfo(GlyphInfo *p) { return Val_ptr(p); }
value raylib_PtrGlyphInfo_isNull(value p) { return Val_bool(Ptr_val(p) == NULL); }
value raylib_PtrGlyphInfo_get(value p, value i) { return Val_GlyphInfo(((GlyphInfo *)Ptr_val(p))[Int_val(i)]); }

static inline Font Font_val(value v)
{
    Font r;
    memcpy(&r, Bp_val(v), sizeof r);
    return r;
}

static inline value Val_Font(Font s)
{
    return Val_opaque(&s, sizeof s);
}

static inline Font *PtrFont_val(value v) { return (Font *)Ptr_val(v); }
static inline value Val_PtrFont(Font *p) { return Val_ptr(p); }
value raylib_PtrFont_isNull(value p) { return Val_bool(Ptr_val(p) == NULL); }
value raylib_PtrFont_get(value p, value i) { return Val_Font(((Font *)Ptr_val(p))[Int_val(i)]); }

static inline Camera3D Camera3D_val(value v)
{
    Camera3D r;
    r.position = Vector3_val(Field(v, 0));
    r.target = Vector3_val(Field(v, 1));
    r.up = Vector3_val(Field(v, 2));
    r.fovy = (float)Double_val(Field(v, 3));
    r.projection = (int)Int_val(Field(v, 4));
    return r;
}

static inline value Val_Camera3D(Camera3D s)
{
    value res;
    Push_roots(r, 5);
    r[0] = Val_Vector3(s.position);
    r[1] = Val_Vector3(s.target);
    r[2] = Val_Vector3(s.up);
    r[3] = copy_double(s.fovy);
    r[4] = Val_int(s.projection);
    res = alloc_tuple(5);
    Field(res, 0) = r[0];
    Field(res, 1) = r[1];
    Field(res, 2) = r[2];
    Field(res, 3) = r[3];
    Field(res, 4) = r[4];
    Pop_roots();
    return res;
}

static inline Camera3D *PtrCamera3D_val(value v) { return (Camera3D *)Ptr_val(v); }
static inline value Val_PtrCamera3D(Camera3D *p) { return Val_ptr(p); }
value raylib_PtrCamera3D_isNull(value p) { return Val_bool(Ptr_val(p) == NULL); }
value raylib_PtrCamera3D_get(value p, value i) { return Val_Camera3D(((Camera3D *)Ptr_val(p))[Int_val(i)]); }

static inline Camera2D Camera2D_val(value v)
{
    Camera2D r;
    r.offset = Vector2_val(Field(v, 0));
    r.target = Vector2_val(Field(v, 1));
    r.rotation = (float)Double_val(Field(v, 2));
    r.zoom = (float)Double_val(Field(v, 3));
    return r;
}

static inline value Val_Camera2D(Camera2D s)
{
    value res;
    Push_roots(r, 4);
    r[0] = Val_Vector2(s.offset);
    r[1] = Val_Vector2(s.target);
    r[2] = copy_double(s.rotation);
    r[3] = copy_double(s.zoom);
    res = alloc_tuple(4);
    Field(res, 0) = r[0];
    Field(res, 1) = r[1];
    Field(res, 2) = r[2];
    Field(res, 3) = r[3];
    Pop_roots();
    return res;
}

static inline Camera2D *PtrCamera2D_val(value v) { return (Camera2D *)Ptr_val(v); }
static inline value Val_PtrCamera2D(Camera2D *p) { return Val_ptr(p); }
value raylib_PtrCamera2D_isNull(value p) { return Val_bool(Ptr_val(p) == NULL); }
value raylib_PtrCamera2D_get(value p, value i) { return Val_Camera2D(((Camera2D *)Ptr_val(p))[Int_val(i)]); }

static inline Mesh Mesh_val(value v)
{
    Mesh r;
    memcpy(&r, Bp_val(v), sizeof r);
    return r;
}

static inline value Val_Mesh(Mesh s)
{
    return Val_opaque(&s, sizeof s);
}

static inline Mesh *PtrMesh_val(value v) { return (Mesh *)Ptr_val(v); }
static inline value Val_PtrMesh(Mesh *p) { return Val_ptr(p); }
value raylib_PtrMesh_isNull(value p) { return Val_bool(Ptr_val(p) == NULL); }
value raylib_PtrMesh_get(value p, value i) { return Val_Mesh(((Mesh *)Ptr_val(p))[Int_val(i)]); }

static inline Shader Shader_val(value v)
{
    Shader r;
    memcpy(&r, Bp_val(v), sizeof r);
    return r;
}

static inline value Val_Shader(Shader s)
{
    return Val_opaque(&s, sizeof s);
}

static inline Shader *PtrShader_val(value v) { return (Shader *)Ptr_val(v); }
static inline value Val_PtrShader(Shader *p) { return Val_ptr(p); }
value raylib_PtrShader_isNull(value p) { return Val_bool(Ptr_val(p) == NULL); }
value raylib_PtrShader_get(value p, value i) { return Val_Shader(((Shader *)Ptr_val(p))[Int_val(i)]); }

static inline MaterialMap MaterialMap_val(value v)
{
    MaterialMap r;
    r.texture = Texture_val(Field(v, 0));
    r.color = Color_of_value(Field(v, 1));
    r.value = (float)Double_val(Field(v, 2));
    return r;
}

static inline value Val_MaterialMap(MaterialMap s)
{
    value res;
    Push_roots(r, 3);
    r[0] = Val_Texture(s.texture);
    r[1] = Val_color(s.color);
    r[2] = copy_double(s.value);
    res = alloc_tuple(3);
    Field(res, 0) = r[0];
    Field(res, 1) = r[1];
    Field(res, 2) = r[2];
    Pop_roots();
    return res;
}

static inline MaterialMap *PtrMaterialMap_val(value v) { return (MaterialMap *)Ptr_val(v); }
static inline value Val_PtrMaterialMap(MaterialMap *p) { return Val_ptr(p); }
value raylib_PtrMaterialMap_isNull(value p) { return Val_bool(Ptr_val(p) == NULL); }
value raylib_PtrMaterialMap_get(value p, value i) { return Val_MaterialMap(((MaterialMap *)Ptr_val(p))[Int_val(i)]); }

static inline Material Material_val(value v)
{
    Material r;
    memcpy(&r, Bp_val(v), sizeof r);
    return r;
}

static inline value Val_Material(Material s)
{
    return Val_opaque(&s, sizeof s);
}

static inline Material *PtrMaterial_val(value v) { return (Material *)Ptr_val(v); }
static inline value Val_PtrMaterial(Material *p) { return Val_ptr(p); }
value raylib_PtrMaterial_isNull(value p) { return Val_bool(Ptr_val(p) == NULL); }
value raylib_PtrMaterial_get(value p, value i) { return Val_Material(((Material *)Ptr_val(p))[Int_val(i)]); }

static inline Transform Transform_val(value v)
{
    Transform r;
    r.translation = Vector3_val(Field(v, 0));
    r.rotation = Vector4_val(Field(v, 1));
    r.scale = Vector3_val(Field(v, 2));
    return r;
}

static inline value Val_Transform(Transform s)
{
    value res;
    Push_roots(r, 3);
    r[0] = Val_Vector3(s.translation);
    r[1] = Val_Vector4(s.rotation);
    r[2] = Val_Vector3(s.scale);
    res = alloc_tuple(3);
    Field(res, 0) = r[0];
    Field(res, 1) = r[1];
    Field(res, 2) = r[2];
    Pop_roots();
    return res;
}

static inline Transform *PtrTransform_val(value v) { return (Transform *)Ptr_val(v); }
static inline value Val_PtrTransform(Transform *p) { return Val_ptr(p); }
value raylib_PtrTransform_isNull(value p) { return Val_bool(Ptr_val(p) == NULL); }
value raylib_PtrTransform_get(value p, value i) { return Val_Transform(((Transform *)Ptr_val(p))[Int_val(i)]); }

static inline BoneInfo BoneInfo_val(value v)
{
    BoneInfo r;
    memcpy(&r, Bp_val(v), sizeof r);
    return r;
}

static inline value Val_BoneInfo(BoneInfo s)
{
    return Val_opaque(&s, sizeof s);
}

static inline BoneInfo *PtrBoneInfo_val(value v) { return (BoneInfo *)Ptr_val(v); }
static inline value Val_PtrBoneInfo(BoneInfo *p) { return Val_ptr(p); }
value raylib_PtrBoneInfo_isNull(value p) { return Val_bool(Ptr_val(p) == NULL); }
value raylib_PtrBoneInfo_get(value p, value i) { return Val_BoneInfo(((BoneInfo *)Ptr_val(p))[Int_val(i)]); }

static inline Model Model_val(value v)
{
    Model r;
    memcpy(&r, Bp_val(v), sizeof r);
    return r;
}

static inline value Val_Model(Model s)
{
    return Val_opaque(&s, sizeof s);
}

static inline Model *PtrModel_val(value v) { return (Model *)Ptr_val(v); }
static inline value Val_PtrModel(Model *p) { return Val_ptr(p); }
value raylib_PtrModel_isNull(value p) { return Val_bool(Ptr_val(p) == NULL); }
value raylib_PtrModel_get(value p, value i) { return Val_Model(((Model *)Ptr_val(p))[Int_val(i)]); }

static inline ModelAnimation ModelAnimation_val(value v)
{
    ModelAnimation r;
    memcpy(&r, Bp_val(v), sizeof r);
    return r;
}

static inline value Val_ModelAnimation(ModelAnimation s)
{
    return Val_opaque(&s, sizeof s);
}

static inline ModelAnimation *PtrModelAnimation_val(value v) { return (ModelAnimation *)Ptr_val(v); }
static inline value Val_PtrModelAnimation(ModelAnimation *p) { return Val_ptr(p); }
value raylib_PtrModelAnimation_isNull(value p) { return Val_bool(Ptr_val(p) == NULL); }
value raylib_PtrModelAnimation_get(value p, value i) { return Val_ModelAnimation(((ModelAnimation *)Ptr_val(p))[Int_val(i)]); }

static inline Ray Ray_val(value v)
{
    Ray r;
    r.position = Vector3_val(Field(v, 0));
    r.direction = Vector3_val(Field(v, 1));
    return r;
}

static inline value Val_Ray(Ray s)
{
    value res;
    Push_roots(r, 2);
    r[0] = Val_Vector3(s.position);
    r[1] = Val_Vector3(s.direction);
    res = alloc_tuple(2);
    Field(res, 0) = r[0];
    Field(res, 1) = r[1];
    Pop_roots();
    return res;
}

static inline Ray *PtrRay_val(value v) { return (Ray *)Ptr_val(v); }
static inline value Val_PtrRay(Ray *p) { return Val_ptr(p); }
value raylib_PtrRay_isNull(value p) { return Val_bool(Ptr_val(p) == NULL); }
value raylib_PtrRay_get(value p, value i) { return Val_Ray(((Ray *)Ptr_val(p))[Int_val(i)]); }

static inline RayCollision RayCollision_val(value v)
{
    RayCollision r;
    r.hit = (bool)Bool_val(Field(v, 0));
    r.distance = (float)Double_val(Field(v, 1));
    r.point = Vector3_val(Field(v, 2));
    r.normal = Vector3_val(Field(v, 3));
    return r;
}

static inline value Val_RayCollision(RayCollision s)
{
    value res;
    Push_roots(r, 4);
    r[0] = Val_bool(s.hit);
    r[1] = copy_double(s.distance);
    r[2] = Val_Vector3(s.point);
    r[3] = Val_Vector3(s.normal);
    res = alloc_tuple(4);
    Field(res, 0) = r[0];
    Field(res, 1) = r[1];
    Field(res, 2) = r[2];
    Field(res, 3) = r[3];
    Pop_roots();
    return res;
}

static inline RayCollision *PtrRayCollision_val(value v) { return (RayCollision *)Ptr_val(v); }
static inline value Val_PtrRayCollision(RayCollision *p) { return Val_ptr(p); }
value raylib_PtrRayCollision_isNull(value p) { return Val_bool(Ptr_val(p) == NULL); }
value raylib_PtrRayCollision_get(value p, value i) { return Val_RayCollision(((RayCollision *)Ptr_val(p))[Int_val(i)]); }

static inline BoundingBox BoundingBox_val(value v)
{
    BoundingBox r;
    r.min = Vector3_val(Field(v, 0));
    r.max = Vector3_val(Field(v, 1));
    return r;
}

static inline value Val_BoundingBox(BoundingBox s)
{
    value res;
    Push_roots(r, 2);
    r[0] = Val_Vector3(s.min);
    r[1] = Val_Vector3(s.max);
    res = alloc_tuple(2);
    Field(res, 0) = r[0];
    Field(res, 1) = r[1];
    Pop_roots();
    return res;
}

static inline BoundingBox *PtrBoundingBox_val(value v) { return (BoundingBox *)Ptr_val(v); }
static inline value Val_PtrBoundingBox(BoundingBox *p) { return Val_ptr(p); }
value raylib_PtrBoundingBox_isNull(value p) { return Val_bool(Ptr_val(p) == NULL); }
value raylib_PtrBoundingBox_get(value p, value i) { return Val_BoundingBox(((BoundingBox *)Ptr_val(p))[Int_val(i)]); }

static inline Wave Wave_val(value v)
{
    Wave r;
    memcpy(&r, Bp_val(v), sizeof r);
    return r;
}

static inline value Val_Wave(Wave s)
{
    return Val_opaque(&s, sizeof s);
}

static inline Wave *PtrWave_val(value v) { return (Wave *)Ptr_val(v); }
static inline value Val_PtrWave(Wave *p) { return Val_ptr(p); }
value raylib_PtrWave_isNull(value p) { return Val_bool(Ptr_val(p) == NULL); }
value raylib_PtrWave_get(value p, value i) { return Val_Wave(((Wave *)Ptr_val(p))[Int_val(i)]); }

static inline AudioStream AudioStream_val(value v)
{
    AudioStream r;
    memcpy(&r, Bp_val(v), sizeof r);
    return r;
}

static inline value Val_AudioStream(AudioStream s)
{
    return Val_opaque(&s, sizeof s);
}

static inline AudioStream *PtrAudioStream_val(value v) { return (AudioStream *)Ptr_val(v); }
static inline value Val_PtrAudioStream(AudioStream *p) { return Val_ptr(p); }
value raylib_PtrAudioStream_isNull(value p) { return Val_bool(Ptr_val(p) == NULL); }
value raylib_PtrAudioStream_get(value p, value i) { return Val_AudioStream(((AudioStream *)Ptr_val(p))[Int_val(i)]); }

static inline Sound Sound_val(value v)
{
    Sound r;
    memcpy(&r, Bp_val(v), sizeof r);
    return r;
}

static inline value Val_Sound(Sound s)
{
    return Val_opaque(&s, sizeof s);
}

static inline Sound *PtrSound_val(value v) { return (Sound *)Ptr_val(v); }
static inline value Val_PtrSound(Sound *p) { return Val_ptr(p); }
value raylib_PtrSound_isNull(value p) { return Val_bool(Ptr_val(p) == NULL); }
value raylib_PtrSound_get(value p, value i) { return Val_Sound(((Sound *)Ptr_val(p))[Int_val(i)]); }

static inline Music Music_val(value v)
{
    Music r;
    memcpy(&r, Bp_val(v), sizeof r);
    return r;
}

static inline value Val_Music(Music s)
{
    return Val_opaque(&s, sizeof s);
}

static inline Music *PtrMusic_val(value v) { return (Music *)Ptr_val(v); }
static inline value Val_PtrMusic(Music *p) { return Val_ptr(p); }
value raylib_PtrMusic_isNull(value p) { return Val_bool(Ptr_val(p) == NULL); }
value raylib_PtrMusic_get(value p, value i) { return Val_Music(((Music *)Ptr_val(p))[Int_val(i)]); }

static inline VrDeviceInfo VrDeviceInfo_val(value v)
{
    VrDeviceInfo r;
    memcpy(&r, Bp_val(v), sizeof r);
    return r;
}

static inline value Val_VrDeviceInfo(VrDeviceInfo s)
{
    return Val_opaque(&s, sizeof s);
}

static inline VrDeviceInfo *PtrVrDeviceInfo_val(value v) { return (VrDeviceInfo *)Ptr_val(v); }
static inline value Val_PtrVrDeviceInfo(VrDeviceInfo *p) { return Val_ptr(p); }
value raylib_PtrVrDeviceInfo_isNull(value p) { return Val_bool(Ptr_val(p) == NULL); }
value raylib_PtrVrDeviceInfo_get(value p, value i) { return Val_VrDeviceInfo(((VrDeviceInfo *)Ptr_val(p))[Int_val(i)]); }

static inline VrStereoConfig VrStereoConfig_val(value v)
{
    VrStereoConfig r;
    memcpy(&r, Bp_val(v), sizeof r);
    return r;
}

static inline value Val_VrStereoConfig(VrStereoConfig s)
{
    return Val_opaque(&s, sizeof s);
}

static inline VrStereoConfig *PtrVrStereoConfig_val(value v) { return (VrStereoConfig *)Ptr_val(v); }
static inline value Val_PtrVrStereoConfig(VrStereoConfig *p) { return Val_ptr(p); }
value raylib_PtrVrStereoConfig_isNull(value p) { return Val_bool(Ptr_val(p) == NULL); }
value raylib_PtrVrStereoConfig_get(value p, value i) { return Val_VrStereoConfig(((VrStereoConfig *)Ptr_val(p))[Int_val(i)]); }

static inline FilePathList FilePathList_val(value v)
{
    FilePathList r;
    memcpy(&r, Bp_val(v), sizeof r);
    return r;
}

static inline value Val_FilePathList(FilePathList s)
{
    return Val_opaque(&s, sizeof s);
}

static inline FilePathList *PtrFilePathList_val(value v) { return (FilePathList *)Ptr_val(v); }
static inline value Val_PtrFilePathList(FilePathList *p) { return Val_ptr(p); }
value raylib_PtrFilePathList_isNull(value p) { return Val_bool(Ptr_val(p) == NULL); }
value raylib_PtrFilePathList_get(value p, value i) { return Val_FilePathList(((FilePathList *)Ptr_val(p))[Int_val(i)]); }

static inline AutomationEvent AutomationEvent_val(value v)
{
    AutomationEvent r;
    memcpy(&r, Bp_val(v), sizeof r);
    return r;
}

static inline value Val_AutomationEvent(AutomationEvent s)
{
    return Val_opaque(&s, sizeof s);
}

static inline AutomationEvent *PtrAutomationEvent_val(value v) { return (AutomationEvent *)Ptr_val(v); }
static inline value Val_PtrAutomationEvent(AutomationEvent *p) { return Val_ptr(p); }
value raylib_PtrAutomationEvent_isNull(value p) { return Val_bool(Ptr_val(p) == NULL); }
value raylib_PtrAutomationEvent_get(value p, value i) { return Val_AutomationEvent(((AutomationEvent *)Ptr_val(p))[Int_val(i)]); }

static inline AutomationEventList AutomationEventList_val(value v)
{
    AutomationEventList r;
    memcpy(&r, Bp_val(v), sizeof r);
    return r;
}

static inline value Val_AutomationEventList(AutomationEventList s)
{
    return Val_opaque(&s, sizeof s);
}

static inline AutomationEventList *PtrAutomationEventList_val(value v) { return (AutomationEventList *)Ptr_val(v); }
static inline value Val_PtrAutomationEventList(AutomationEventList *p) { return Val_ptr(p); }
value raylib_PtrAutomationEventList_isNull(value p) { return Val_bool(Ptr_val(p) == NULL); }
value raylib_PtrAutomationEventList_get(value p, value i) { return Val_AutomationEventList(((AutomationEventList *)Ptr_val(p))[Int_val(i)]); }

static inline void *PtrVoid_val(value v) { return (void *)Ptr_val(v); }
static inline value Val_PtrVoid(void *p) { return Val_ptr(p); }
value raylib_PtrVoid_isNull(value p) { return Val_bool(Ptr_val(p) == NULL); }

static inline char *PtrChar_val(value v) { return (char *)Ptr_val(v); }
static inline value Val_PtrChar(char *p) { return Val_ptr(p); }
value raylib_PtrChar_isNull(value p) { return Val_bool(Ptr_val(p) == NULL); }
value raylib_PtrChar_get(value p, value i) { return Val_int(((char *)Ptr_val(p))[Int_val(i)]); }

static inline unsigned char *PtrUChar_val(value v) { return (unsigned char *)Ptr_val(v); }
static inline value Val_PtrUChar(unsigned char *p) { return Val_ptr(p); }
value raylib_PtrUChar_isNull(value p) { return Val_bool(Ptr_val(p) == NULL); }
value raylib_PtrUChar_get(value p, value i) { return Val_int(((unsigned char *)Ptr_val(p))[Int_val(i)]); }

static inline int *PtrInt_val(value v) { return (int *)Ptr_val(v); }
static inline value Val_PtrInt(int *p) { return Val_ptr(p); }
value raylib_PtrInt_isNull(value p) { return Val_bool(Ptr_val(p) == NULL); }
value raylib_PtrInt_get(value p, value i) { return Val_int(((int *)Ptr_val(p))[Int_val(i)]); }

static inline unsigned int *PtrUInt_val(value v) { return (unsigned int *)Ptr_val(v); }
static inline value Val_PtrUInt(unsigned int *p) { return Val_ptr(p); }
value raylib_PtrUInt_isNull(value p) { return Val_bool(Ptr_val(p) == NULL); }
value raylib_PtrUInt_get(value p, value i) { return Val_int(((unsigned int *)Ptr_val(p))[Int_val(i)]); }

static inline short *PtrShort_val(value v) { return (short *)Ptr_val(v); }
static inline value Val_PtrShort(short *p) { return Val_ptr(p); }
value raylib_PtrShort_isNull(value p) { return Val_bool(Ptr_val(p) == NULL); }
value raylib_PtrShort_get(value p, value i) { return Val_int(((short *)Ptr_val(p))[Int_val(i)]); }

static inline unsigned short *PtrUShort_val(value v) { return (unsigned short *)Ptr_val(v); }
static inline value Val_PtrUShort(unsigned short *p) { return Val_ptr(p); }
value raylib_PtrUShort_isNull(value p) { return Val_bool(Ptr_val(p) == NULL); }
value raylib_PtrUShort_get(value p, value i) { return Val_int(((unsigned short *)Ptr_val(p))[Int_val(i)]); }

static inline float *PtrFloat_val(value v) { return (float *)Ptr_val(v); }
static inline value Val_PtrFloat(float *p) { return Val_ptr(p); }
value raylib_PtrFloat_isNull(value p) { return Val_bool(Ptr_val(p) == NULL); }
value raylib_PtrFloat_get(value p, value i) { return copy_double(((float *)Ptr_val(p))[Int_val(i)]); }

static inline double *PtrDouble_val(value v) { return (double *)Ptr_val(v); }
static inline value Val_PtrDouble(double *p) { return Val_ptr(p); }
value raylib_PtrDouble_isNull(value p) { return Val_bool(Ptr_val(p) == NULL); }
value raylib_PtrDouble_get(value p, value i) { return copy_double(((double *)Ptr_val(p))[Int_val(i)]); }

static inline const char * *PtrStr_val(value v) { return (const char * *)Ptr_val(v); }
static inline value Val_PtrStr(const char * *p) { return Val_ptr(p); }
value raylib_PtrStr_isNull(value p) { return Val_bool(Ptr_val(p) == NULL); }
value raylib_PtrStr_get(value p, value i) { return Val_string(((const char * *)Ptr_val(p))[Int_val(i)]); }

static inline Color *PtrColor_val(value v) { return (Color *)Ptr_val(v); }
static inline value Val_PtrColor(Color *p) { return Val_ptr(p); }
value raylib_PtrColor_isNull(value p) { return Val_bool(Ptr_val(p) == NULL); }
value raylib_PtrColor_get(value p, value i) { return Val_color(((Color *)Ptr_val(p))[Int_val(i)]); }

value raylib_PtrChar_toString(value p) { return Val_string((const char *)Ptr_val(p)); }

value raylib_InitWindow(value width, value height, value title)
{
    InitWindow((int)Int_val(width), (int)Int_val(height), (const char *)String_val(title));
    return Val_unit;
}

value raylib_CloseWindow(value unit)
{
    CloseWindow();
    return Val_unit;
}

value raylib_WindowShouldClose(value unit)
{
    bool result = WindowShouldClose();
    return Val_bool(result);
}

value raylib_IsWindowReady(value unit)
{
    bool result = IsWindowReady();
    return Val_bool(result);
}

value raylib_IsWindowFullscreen(value unit)
{
    bool result = IsWindowFullscreen();
    return Val_bool(result);
}

value raylib_IsWindowHidden(value unit)
{
    bool result = IsWindowHidden();
    return Val_bool(result);
}

value raylib_IsWindowMinimized(value unit)
{
    bool result = IsWindowMinimized();
    return Val_bool(result);
}

value raylib_IsWindowMaximized(value unit)
{
    bool result = IsWindowMaximized();
    return Val_bool(result);
}

value raylib_IsWindowFocused(value unit)
{
    bool result = IsWindowFocused();
    return Val_bool(result);
}

value raylib_IsWindowResized(value unit)
{
    bool result = IsWindowResized();
    return Val_bool(result);
}

value raylib_IsWindowState(value flag)
{
    bool result = IsWindowState((unsigned int)Int_val(flag));
    return Val_bool(result);
}

value raylib_SetWindowState(value flags)
{
    SetWindowState((unsigned int)Int_val(flags));
    return Val_unit;
}

value raylib_ClearWindowState(value flags)
{
    ClearWindowState((unsigned int)Int_val(flags));
    return Val_unit;
}

value raylib_ToggleFullscreen(value unit)
{
    ToggleFullscreen();
    return Val_unit;
}

value raylib_ToggleBorderlessWindowed(value unit)
{
    ToggleBorderlessWindowed();
    return Val_unit;
}

value raylib_MaximizeWindow(value unit)
{
    MaximizeWindow();
    return Val_unit;
}

value raylib_MinimizeWindow(value unit)
{
    MinimizeWindow();
    return Val_unit;
}

value raylib_RestoreWindow(value unit)
{
    RestoreWindow();
    return Val_unit;
}

value raylib_SetWindowIcon(value image)
{
    SetWindowIcon(Image_val(image));
    return Val_unit;
}

value raylib_SetWindowIcons(value images, value count)
{
    SetWindowIcons(PtrImage_val(images), (int)Int_val(count));
    return Val_unit;
}

value raylib_SetWindowTitle(value title)
{
    SetWindowTitle((const char *)String_val(title));
    return Val_unit;
}

value raylib_SetWindowPosition(value x, value y)
{
    SetWindowPosition((int)Int_val(x), (int)Int_val(y));
    return Val_unit;
}

value raylib_SetWindowMonitor(value monitor)
{
    SetWindowMonitor((int)Int_val(monitor));
    return Val_unit;
}

value raylib_SetWindowMinSize(value width, value height)
{
    SetWindowMinSize((int)Int_val(width), (int)Int_val(height));
    return Val_unit;
}

value raylib_SetWindowMaxSize(value width, value height)
{
    SetWindowMaxSize((int)Int_val(width), (int)Int_val(height));
    return Val_unit;
}

value raylib_SetWindowSize(value width, value height)
{
    SetWindowSize((int)Int_val(width), (int)Int_val(height));
    return Val_unit;
}

value raylib_SetWindowOpacity(value opacity)
{
    SetWindowOpacity((float)Double_val(opacity));
    return Val_unit;
}

value raylib_SetWindowFocused(value unit)
{
    SetWindowFocused();
    return Val_unit;
}

value raylib_GetWindowHandle(value unit)
{
    void* result = GetWindowHandle();
    return Val_PtrVoid(result);
}

value raylib_GetScreenWidth(value unit)
{
    int result = GetScreenWidth();
    return Val_int(result);
}

value raylib_GetScreenHeight(value unit)
{
    int result = GetScreenHeight();
    return Val_int(result);
}

value raylib_GetRenderWidth(value unit)
{
    int result = GetRenderWidth();
    return Val_int(result);
}

value raylib_GetRenderHeight(value unit)
{
    int result = GetRenderHeight();
    return Val_int(result);
}

value raylib_GetMonitorCount(value unit)
{
    int result = GetMonitorCount();
    return Val_int(result);
}

value raylib_GetCurrentMonitor(value unit)
{
    int result = GetCurrentMonitor();
    return Val_int(result);
}

value raylib_GetMonitorPosition(value monitor)
{
    Vector2 result = GetMonitorPosition((int)Int_val(monitor));
    return Val_Vector2(result);
}

value raylib_GetMonitorWidth(value monitor)
{
    int result = GetMonitorWidth((int)Int_val(monitor));
    return Val_int(result);
}

value raylib_GetMonitorHeight(value monitor)
{
    int result = GetMonitorHeight((int)Int_val(monitor));
    return Val_int(result);
}

value raylib_GetMonitorPhysicalWidth(value monitor)
{
    int result = GetMonitorPhysicalWidth((int)Int_val(monitor));
    return Val_int(result);
}

value raylib_GetMonitorPhysicalHeight(value monitor)
{
    int result = GetMonitorPhysicalHeight((int)Int_val(monitor));
    return Val_int(result);
}

value raylib_GetMonitorRefreshRate(value monitor)
{
    int result = GetMonitorRefreshRate((int)Int_val(monitor));
    return Val_int(result);
}

value raylib_GetWindowPosition(value unit)
{
    Vector2 result = GetWindowPosition();
    return Val_Vector2(result);
}

value raylib_GetWindowScaleDPI(value unit)
{
    Vector2 result = GetWindowScaleDPI();
    return Val_Vector2(result);
}

value raylib_GetMonitorName(value monitor)
{
    const char * result = GetMonitorName((int)Int_val(monitor));
    return Val_string(result);
}

value raylib_SetClipboardText(value text)
{
    SetClipboardText((const char *)String_val(text));
    return Val_unit;
}

value raylib_GetClipboardText(value unit)
{
    const char * result = GetClipboardText();
    return Val_string(result);
}

value raylib_GetClipboardImage(value unit)
{
    Image result = GetClipboardImage();
    return Val_Image(result);
}

value raylib_EnableEventWaiting(value unit)
{
    EnableEventWaiting();
    return Val_unit;
}

value raylib_DisableEventWaiting(value unit)
{
    DisableEventWaiting();
    return Val_unit;
}

value raylib_ShowCursor(value unit)
{
    ShowCursor();
    return Val_unit;
}

value raylib_HideCursor(value unit)
{
    HideCursor();
    return Val_unit;
}

value raylib_IsCursorHidden(value unit)
{
    bool result = IsCursorHidden();
    return Val_bool(result);
}

value raylib_EnableCursor(value unit)
{
    EnableCursor();
    return Val_unit;
}

value raylib_DisableCursor(value unit)
{
    DisableCursor();
    return Val_unit;
}

value raylib_IsCursorOnScreen(value unit)
{
    bool result = IsCursorOnScreen();
    return Val_bool(result);
}

value raylib_ClearBackground(value color)
{
    ClearBackground(Color_of_value(color));
    return Val_unit;
}

value raylib_BeginDrawing(value unit)
{
    BeginDrawing();
    return Val_unit;
}

value raylib_EndDrawing(value unit)
{
    EndDrawing();
    return Val_unit;
}

value raylib_BeginMode2D(value camera)
{
    BeginMode2D(Camera2D_val(camera));
    return Val_unit;
}

value raylib_EndMode2D(value unit)
{
    EndMode2D();
    return Val_unit;
}

value raylib_BeginMode3D(value camera)
{
    BeginMode3D(Camera3D_val(camera));
    return Val_unit;
}

value raylib_EndMode3D(value unit)
{
    EndMode3D();
    return Val_unit;
}

value raylib_BeginTextureMode(value target)
{
    BeginTextureMode(RenderTexture_val(target));
    return Val_unit;
}

value raylib_EndTextureMode(value unit)
{
    EndTextureMode();
    return Val_unit;
}

value raylib_BeginShaderMode(value shader)
{
    BeginShaderMode(Shader_val(shader));
    return Val_unit;
}

value raylib_EndShaderMode(value unit)
{
    EndShaderMode();
    return Val_unit;
}

value raylib_BeginBlendMode(value mode)
{
    BeginBlendMode((int)Int_val(mode));
    return Val_unit;
}

value raylib_EndBlendMode(value unit)
{
    EndBlendMode();
    return Val_unit;
}

value raylib_BeginScissorMode(value x, value y, value width, value height)
{
    BeginScissorMode((int)Int_val(x), (int)Int_val(y), (int)Int_val(width), (int)Int_val(height));
    return Val_unit;
}

value raylib_EndScissorMode(value unit)
{
    EndScissorMode();
    return Val_unit;
}

value raylib_BeginVrStereoMode(value config)
{
    BeginVrStereoMode(VrStereoConfig_val(config));
    return Val_unit;
}

value raylib_EndVrStereoMode(value unit)
{
    EndVrStereoMode();
    return Val_unit;
}

value raylib_LoadVrStereoConfig(value device)
{
    VrStereoConfig result = LoadVrStereoConfig(VrDeviceInfo_val(device));
    return Val_VrStereoConfig(result);
}

value raylib_UnloadVrStereoConfig(value config)
{
    UnloadVrStereoConfig(VrStereoConfig_val(config));
    return Val_unit;
}

value raylib_LoadShader(value vsFileName, value fsFileName)
{
    Shader result = LoadShader((const char *)String_val(vsFileName), (const char *)String_val(fsFileName));
    return Val_Shader(result);
}

value raylib_LoadShaderFromMemory(value vsCode, value fsCode)
{
    Shader result = LoadShaderFromMemory((const char *)String_val(vsCode), (const char *)String_val(fsCode));
    return Val_Shader(result);
}

value raylib_IsShaderValid(value shader)
{
    bool result = IsShaderValid(Shader_val(shader));
    return Val_bool(result);
}

value raylib_GetShaderLocation(value shader, value uniformName)
{
    int result = GetShaderLocation(Shader_val(shader), (const char *)String_val(uniformName));
    return Val_int(result);
}

value raylib_GetShaderLocationAttrib(value shader, value attribName)
{
    int result = GetShaderLocationAttrib(Shader_val(shader), (const char *)String_val(attribName));
    return Val_int(result);
}

value raylib_SetShaderValue(value shader, value locIndex, value value_, value uniformType)
{
    SetShaderValue(Shader_val(shader), (int)Int_val(locIndex), PtrVoid_val(value_), (int)Int_val(uniformType));
    return Val_unit;
}

value raylib_SetShaderValueV(value shader, value locIndex, value value_, value uniformType, value count)
{
    SetShaderValueV(Shader_val(shader), (int)Int_val(locIndex), PtrVoid_val(value_), (int)Int_val(uniformType), (int)Int_val(count));
    return Val_unit;
}

value raylib_SetShaderValueMatrix(value shader, value locIndex, value mat)
{
    SetShaderValueMatrix(Shader_val(shader), (int)Int_val(locIndex), Matrix_val(mat));
    return Val_unit;
}

value raylib_SetShaderValueTexture(value shader, value locIndex, value texture)
{
    SetShaderValueTexture(Shader_val(shader), (int)Int_val(locIndex), Texture_val(texture));
    return Val_unit;
}

value raylib_UnloadShader(value shader)
{
    UnloadShader(Shader_val(shader));
    return Val_unit;
}

value raylib_GetScreenToWorldRay(value position, value camera)
{
    Ray result = GetScreenToWorldRay(Vector2_val(position), Camera3D_val(camera));
    return Val_Ray(result);
}

value raylib_GetScreenToWorldRayEx(value position, value camera, value width, value height)
{
    Ray result = GetScreenToWorldRayEx(Vector2_val(position), Camera3D_val(camera), (int)Int_val(width), (int)Int_val(height));
    return Val_Ray(result);
}

value raylib_GetWorldToScreen(value position, value camera)
{
    Vector2 result = GetWorldToScreen(Vector3_val(position), Camera3D_val(camera));
    return Val_Vector2(result);
}

value raylib_GetWorldToScreenEx(value position, value camera, value width, value height)
{
    Vector2 result = GetWorldToScreenEx(Vector3_val(position), Camera3D_val(camera), (int)Int_val(width), (int)Int_val(height));
    return Val_Vector2(result);
}

value raylib_GetWorldToScreen2D(value position, value camera)
{
    Vector2 result = GetWorldToScreen2D(Vector2_val(position), Camera2D_val(camera));
    return Val_Vector2(result);
}

value raylib_GetScreenToWorld2D(value position, value camera)
{
    Vector2 result = GetScreenToWorld2D(Vector2_val(position), Camera2D_val(camera));
    return Val_Vector2(result);
}

value raylib_GetCameraMatrix(value camera)
{
    Matrix result = GetCameraMatrix(Camera3D_val(camera));
    return Val_Matrix(result);
}

value raylib_GetCameraMatrix2D(value camera)
{
    Matrix result = GetCameraMatrix2D(Camera2D_val(camera));
    return Val_Matrix(result);
}

value raylib_SetTargetFPS(value fps)
{
    SetTargetFPS((int)Int_val(fps));
    return Val_unit;
}

value raylib_GetFrameTime(value unit)
{
    float result = GetFrameTime();
    return copy_double(result);
}

value raylib_GetTime(value unit)
{
    double result = GetTime();
    return copy_double(result);
}

value raylib_GetFPS(value unit)
{
    int result = GetFPS();
    return Val_int(result);
}

value raylib_SwapScreenBuffer(value unit)
{
    SwapScreenBuffer();
    return Val_unit;
}

value raylib_PollInputEvents(value unit)
{
    PollInputEvents();
    return Val_unit;
}

value raylib_WaitTime(value seconds)
{
    WaitTime((double)Double_val(seconds));
    return Val_unit;
}

value raylib_SetRandomSeed(value seed)
{
    SetRandomSeed((unsigned int)Int_val(seed));
    return Val_unit;
}

value raylib_GetRandomValue(value min, value max)
{
    int result = GetRandomValue((int)Int_val(min), (int)Int_val(max));
    return Val_int(result);
}

value raylib_LoadRandomSequence(value count, value min, value max)
{
    int* result = LoadRandomSequence((unsigned int)Int_val(count), (int)Int_val(min), (int)Int_val(max));
    return Val_PtrInt(result);
}

value raylib_UnloadRandomSequence(value sequence)
{
    UnloadRandomSequence(PtrInt_val(sequence));
    return Val_unit;
}

value raylib_TakeScreenshot(value fileName)
{
    TakeScreenshot((const char *)String_val(fileName));
    return Val_unit;
}

value raylib_SetConfigFlags(value flags)
{
    SetConfigFlags((unsigned int)Int_val(flags));
    return Val_unit;
}

value raylib_OpenURL(value url)
{
    OpenURL((const char *)String_val(url));
    return Val_unit;
}

/*
value raylib_TraceLog(value logLevel, value text)
{
    TraceLog((int)Int_val(logLevel), (const char *)String_val(text));
    return Val_unit;
}
*/

value raylib_SetTraceLogLevel(value logLevel)
{
    SetTraceLogLevel((int)Int_val(logLevel));
    return Val_unit;
}

value raylib_MemAlloc(value size)
{
    void* result = MemAlloc((unsigned int)Int_val(size));
    return Val_PtrVoid(result);
}

value raylib_MemRealloc(value ptr, value size)
{
    void* result = MemRealloc(PtrVoid_val(ptr), (unsigned int)Int_val(size));
    return Val_PtrVoid(result);
}

value raylib_MemFree(value ptr)
{
    MemFree(PtrVoid_val(ptr));
    return Val_unit;
}

/*
value raylib_SetTraceLogCallback(value callback)
{
    SetTraceLogCallback(UNKNOWN(callback));
    return Val_unit;
}
*/

/*
value raylib_SetLoadFileDataCallback(value callback)
{
    SetLoadFileDataCallback(UNKNOWN(callback));
    return Val_unit;
}
*/

/*
value raylib_SetSaveFileDataCallback(value callback)
{
    SetSaveFileDataCallback(UNKNOWN(callback));
    return Val_unit;
}
*/

/*
value raylib_SetLoadFileTextCallback(value callback)
{
    SetLoadFileTextCallback(UNKNOWN(callback));
    return Val_unit;
}
*/

/*
value raylib_SetSaveFileTextCallback(value callback)
{
    SetSaveFileTextCallback(UNKNOWN(callback));
    return Val_unit;
}
*/

value raylib_LoadFileData(value fileName, value dataSize)
{
    int io1 = Int_val(dataSize);
    unsigned char* result = LoadFileData((const char *)String_val(fileName), &io1);
    {
        value res;
        Push_roots(r, 2);
        r[0] = Val_PtrUChar(result);
        r[1] = Val_int(io1);
        res = alloc_tuple(2);
        Field(res, 0) = r[0];
        Field(res, 1) = r[1];
        Pop_roots();
        return res;
    }
}

value raylib_UnloadFileData(value data)
{
    UnloadFileData(PtrUChar_val(data));
    return Val_unit;
}

value raylib_SaveFileData(value fileName, value data, value dataSize)
{
    bool result = SaveFileData((const char *)String_val(fileName), PtrVoid_val(data), (int)Int_val(dataSize));
    return Val_bool(result);
}

value raylib_ExportDataAsCode(value data, value dataSize, value fileName)
{
    mlsize_t n0 = Wosize_val(data);
    unsigned char *arr0 = n0 ? (unsigned char *)malloc(n0 * sizeof(unsigned char)) : NULL;
    { mlsize_t k; for (k = 0; k < n0; k++) arr0[k] = (unsigned char)Int_val(Field(data, k)); }
    bool result = ExportDataAsCode(arr0, (int)Int_val(dataSize), (const char *)String_val(fileName));
    free(arr0);
    return Val_bool(result);
}

value raylib_LoadFileText(value fileName)
{
    char* result = LoadFileText((const char *)String_val(fileName));
    return Val_PtrChar(result);
}

value raylib_UnloadFileText(value text)
{
    UnloadFileText(PtrChar_val(text));
    return Val_unit;
}

value raylib_SaveFileText(value fileName, value text)
{
    bool result = SaveFileText((const char *)String_val(fileName), PtrChar_val(text));
    return Val_bool(result);
}

value raylib_FileExists(value fileName)
{
    bool result = FileExists((const char *)String_val(fileName));
    return Val_bool(result);
}

value raylib_DirectoryExists(value dirPath)
{
    bool result = DirectoryExists((const char *)String_val(dirPath));
    return Val_bool(result);
}

value raylib_IsFileExtension(value fileName, value ext)
{
    bool result = IsFileExtension((const char *)String_val(fileName), (const char *)String_val(ext));
    return Val_bool(result);
}

value raylib_GetFileLength(value fileName)
{
    int result = GetFileLength((const char *)String_val(fileName));
    return Val_int(result);
}

value raylib_GetFileExtension(value fileName)
{
    const char * result = GetFileExtension((const char *)String_val(fileName));
    return Val_string(result);
}

value raylib_GetFileName(value filePath)
{
    const char * result = GetFileName((const char *)String_val(filePath));
    return Val_string(result);
}

value raylib_GetFileNameWithoutExt(value filePath)
{
    const char * result = GetFileNameWithoutExt((const char *)String_val(filePath));
    return Val_string(result);
}

value raylib_GetDirectoryPath(value filePath)
{
    const char * result = GetDirectoryPath((const char *)String_val(filePath));
    return Val_string(result);
}

value raylib_GetPrevDirectoryPath(value dirPath)
{
    const char * result = GetPrevDirectoryPath((const char *)String_val(dirPath));
    return Val_string(result);
}

value raylib_GetWorkingDirectory(value unit)
{
    const char * result = GetWorkingDirectory();
    return Val_string(result);
}

value raylib_GetApplicationDirectory(value unit)
{
    const char * result = GetApplicationDirectory();
    return Val_string(result);
}

value raylib_MakeDirectory(value dirPath)
{
    int result = MakeDirectory((const char *)String_val(dirPath));
    return Val_int(result);
}

value raylib_ChangeDirectory(value dir)
{
    bool result = ChangeDirectory((const char *)String_val(dir));
    return Val_bool(result);
}

value raylib_IsPathFile(value path)
{
    bool result = IsPathFile((const char *)String_val(path));
    return Val_bool(result);
}

value raylib_IsFileNameValid(value fileName)
{
    bool result = IsFileNameValid((const char *)String_val(fileName));
    return Val_bool(result);
}

value raylib_LoadDirectoryFiles(value dirPath)
{
    FilePathList result = LoadDirectoryFiles((const char *)String_val(dirPath));
    return Val_FilePathList(result);
}

value raylib_LoadDirectoryFilesEx(value basePath, value filter, value scanSubdirs)
{
    FilePathList result = LoadDirectoryFilesEx((const char *)String_val(basePath), (const char *)String_val(filter), (bool)Bool_val(scanSubdirs));
    return Val_FilePathList(result);
}

value raylib_UnloadDirectoryFiles(value files)
{
    UnloadDirectoryFiles(FilePathList_val(files));
    return Val_unit;
}

value raylib_IsFileDropped(value unit)
{
    bool result = IsFileDropped();
    return Val_bool(result);
}

value raylib_LoadDroppedFiles(value unit)
{
    FilePathList result = LoadDroppedFiles();
    return Val_FilePathList(result);
}

value raylib_UnloadDroppedFiles(value files)
{
    UnloadDroppedFiles(FilePathList_val(files));
    return Val_unit;
}

value raylib_GetFileModTime(value fileName)
{
    long result = GetFileModTime((const char *)String_val(fileName));
    return Val_int(result);
}

value raylib_CompressData(value data, value dataSize, value compDataSize)
{
    mlsize_t n0 = Wosize_val(data);
    unsigned char *arr0 = n0 ? (unsigned char *)malloc(n0 * sizeof(unsigned char)) : NULL;
    { mlsize_t k; for (k = 0; k < n0; k++) arr0[k] = (unsigned char)Int_val(Field(data, k)); }
    int io2 = Int_val(compDataSize);
    unsigned char* result = CompressData(arr0, (int)Int_val(dataSize), &io2);
    free(arr0);
    {
        value res;
        Push_roots(r, 2);
        r[0] = Val_PtrUChar(result);
        r[1] = Val_int(io2);
        res = alloc_tuple(2);
        Field(res, 0) = r[0];
        Field(res, 1) = r[1];
        Pop_roots();
        return res;
    }
}

value raylib_DecompressData(value compData, value compDataSize, value dataSize)
{
    mlsize_t n0 = Wosize_val(compData);
    unsigned char *arr0 = n0 ? (unsigned char *)malloc(n0 * sizeof(unsigned char)) : NULL;
    { mlsize_t k; for (k = 0; k < n0; k++) arr0[k] = (unsigned char)Int_val(Field(compData, k)); }
    int io2 = Int_val(dataSize);
    unsigned char* result = DecompressData(arr0, (int)Int_val(compDataSize), &io2);
    free(arr0);
    {
        value res;
        Push_roots(r, 2);
        r[0] = Val_PtrUChar(result);
        r[1] = Val_int(io2);
        res = alloc_tuple(2);
        Field(res, 0) = r[0];
        Field(res, 1) = r[1];
        Pop_roots();
        return res;
    }
}

value raylib_EncodeDataBase64(value data, value dataSize, value outputSize)
{
    mlsize_t n0 = Wosize_val(data);
    unsigned char *arr0 = n0 ? (unsigned char *)malloc(n0 * sizeof(unsigned char)) : NULL;
    { mlsize_t k; for (k = 0; k < n0; k++) arr0[k] = (unsigned char)Int_val(Field(data, k)); }
    int io2 = Int_val(outputSize);
    char* result = EncodeDataBase64(arr0, (int)Int_val(dataSize), &io2);
    free(arr0);
    {
        value res;
        Push_roots(r, 2);
        r[0] = Val_PtrChar(result);
        r[1] = Val_int(io2);
        res = alloc_tuple(2);
        Field(res, 0) = r[0];
        Field(res, 1) = r[1];
        Pop_roots();
        return res;
    }
}

value raylib_DecodeDataBase64(value data, value outputSize)
{
    mlsize_t n0 = Wosize_val(data);
    unsigned char *arr0 = n0 ? (unsigned char *)malloc(n0 * sizeof(unsigned char)) : NULL;
    { mlsize_t k; for (k = 0; k < n0; k++) arr0[k] = (unsigned char)Int_val(Field(data, k)); }
    int io1 = Int_val(outputSize);
    unsigned char* result = DecodeDataBase64(arr0, &io1);
    free(arr0);
    {
        value res;
        Push_roots(r, 2);
        r[0] = Val_PtrUChar(result);
        r[1] = Val_int(io1);
        res = alloc_tuple(2);
        Field(res, 0) = r[0];
        Field(res, 1) = r[1];
        Pop_roots();
        return res;
    }
}

value raylib_ComputeCRC32(value data, value dataSize)
{
    unsigned int result = ComputeCRC32(PtrUChar_val(data), (int)Int_val(dataSize));
    return Val_int(result);
}

value raylib_ComputeMD5(value data, value dataSize)
{
    unsigned int* result = ComputeMD5(PtrUChar_val(data), (int)Int_val(dataSize));
    return Val_PtrUInt(result);
}

value raylib_ComputeSHA1(value data, value dataSize)
{
    unsigned int* result = ComputeSHA1(PtrUChar_val(data), (int)Int_val(dataSize));
    return Val_PtrUInt(result);
}

value raylib_LoadAutomationEventList(value fileName)
{
    AutomationEventList result = LoadAutomationEventList((const char *)String_val(fileName));
    return Val_AutomationEventList(result);
}

value raylib_UnloadAutomationEventList(value list)
{
    UnloadAutomationEventList(AutomationEventList_val(list));
    return Val_unit;
}

value raylib_ExportAutomationEventList(value list, value fileName)
{
    bool result = ExportAutomationEventList(AutomationEventList_val(list), (const char *)String_val(fileName));
    return Val_bool(result);
}

value raylib_SetAutomationEventList(value list)
{
    SetAutomationEventList(PtrAutomationEventList_val(list));
    return Val_unit;
}

value raylib_SetAutomationEventBaseFrame(value frame)
{
    SetAutomationEventBaseFrame((int)Int_val(frame));
    return Val_unit;
}

value raylib_StartAutomationEventRecording(value unit)
{
    StartAutomationEventRecording();
    return Val_unit;
}

value raylib_StopAutomationEventRecording(value unit)
{
    StopAutomationEventRecording();
    return Val_unit;
}

value raylib_PlayAutomationEvent(value event)
{
    PlayAutomationEvent(AutomationEvent_val(event));
    return Val_unit;
}

value raylib_IsKeyPressed(value key)
{
    bool result = IsKeyPressed((int)Int_val(key));
    return Val_bool(result);
}

value raylib_IsKeyPressedRepeat(value key)
{
    bool result = IsKeyPressedRepeat((int)Int_val(key));
    return Val_bool(result);
}

value raylib_IsKeyDown(value key)
{
    bool result = IsKeyDown((int)Int_val(key));
    return Val_bool(result);
}

value raylib_IsKeyReleased(value key)
{
    bool result = IsKeyReleased((int)Int_val(key));
    return Val_bool(result);
}

value raylib_IsKeyUp(value key)
{
    bool result = IsKeyUp((int)Int_val(key));
    return Val_bool(result);
}

value raylib_GetKeyPressed(value unit)
{
    int result = GetKeyPressed();
    return Val_int(result);
}

value raylib_GetCharPressed(value unit)
{
    int result = GetCharPressed();
    return Val_int(result);
}

value raylib_SetExitKey(value key)
{
    SetExitKey((int)Int_val(key));
    return Val_unit;
}

value raylib_IsGamepadAvailable(value gamepad)
{
    bool result = IsGamepadAvailable((int)Int_val(gamepad));
    return Val_bool(result);
}

value raylib_GetGamepadName(value gamepad)
{
    const char * result = GetGamepadName((int)Int_val(gamepad));
    return Val_string(result);
}

value raylib_IsGamepadButtonPressed(value gamepad, value button)
{
    bool result = IsGamepadButtonPressed((int)Int_val(gamepad), (int)Int_val(button));
    return Val_bool(result);
}

value raylib_IsGamepadButtonDown(value gamepad, value button)
{
    bool result = IsGamepadButtonDown((int)Int_val(gamepad), (int)Int_val(button));
    return Val_bool(result);
}

value raylib_IsGamepadButtonReleased(value gamepad, value button)
{
    bool result = IsGamepadButtonReleased((int)Int_val(gamepad), (int)Int_val(button));
    return Val_bool(result);
}

value raylib_IsGamepadButtonUp(value gamepad, value button)
{
    bool result = IsGamepadButtonUp((int)Int_val(gamepad), (int)Int_val(button));
    return Val_bool(result);
}

value raylib_GetGamepadButtonPressed(value unit)
{
    int result = GetGamepadButtonPressed();
    return Val_int(result);
}

value raylib_GetGamepadAxisCount(value gamepad)
{
    int result = GetGamepadAxisCount((int)Int_val(gamepad));
    return Val_int(result);
}

value raylib_GetGamepadAxisMovement(value gamepad, value axis)
{
    float result = GetGamepadAxisMovement((int)Int_val(gamepad), (int)Int_val(axis));
    return copy_double(result);
}

value raylib_SetGamepadMappings(value mappings)
{
    int result = SetGamepadMappings((const char *)String_val(mappings));
    return Val_int(result);
}

value raylib_SetGamepadVibration(value gamepad, value leftMotor, value rightMotor, value duration)
{
    SetGamepadVibration((int)Int_val(gamepad), (float)Double_val(leftMotor), (float)Double_val(rightMotor), (float)Double_val(duration));
    return Val_unit;
}

value raylib_IsMouseButtonPressed(value button)
{
    bool result = IsMouseButtonPressed((int)Int_val(button));
    return Val_bool(result);
}

value raylib_IsMouseButtonDown(value button)
{
    bool result = IsMouseButtonDown((int)Int_val(button));
    return Val_bool(result);
}

value raylib_IsMouseButtonReleased(value button)
{
    bool result = IsMouseButtonReleased((int)Int_val(button));
    return Val_bool(result);
}

value raylib_IsMouseButtonUp(value button)
{
    bool result = IsMouseButtonUp((int)Int_val(button));
    return Val_bool(result);
}

value raylib_GetMouseX(value unit)
{
    int result = GetMouseX();
    return Val_int(result);
}

value raylib_GetMouseY(value unit)
{
    int result = GetMouseY();
    return Val_int(result);
}

value raylib_GetMousePosition(value unit)
{
    Vector2 result = GetMousePosition();
    return Val_Vector2(result);
}

value raylib_GetMouseDelta(value unit)
{
    Vector2 result = GetMouseDelta();
    return Val_Vector2(result);
}

value raylib_SetMousePosition(value x, value y)
{
    SetMousePosition((int)Int_val(x), (int)Int_val(y));
    return Val_unit;
}

value raylib_SetMouseOffset(value offsetX, value offsetY)
{
    SetMouseOffset((int)Int_val(offsetX), (int)Int_val(offsetY));
    return Val_unit;
}

value raylib_SetMouseScale(value scaleX, value scaleY)
{
    SetMouseScale((float)Double_val(scaleX), (float)Double_val(scaleY));
    return Val_unit;
}

value raylib_GetMouseWheelMove(value unit)
{
    float result = GetMouseWheelMove();
    return copy_double(result);
}

value raylib_GetMouseWheelMoveV(value unit)
{
    Vector2 result = GetMouseWheelMoveV();
    return Val_Vector2(result);
}

value raylib_SetMouseCursor(value cursor)
{
    SetMouseCursor((int)Int_val(cursor));
    return Val_unit;
}

value raylib_GetTouchX(value unit)
{
    int result = GetTouchX();
    return Val_int(result);
}

value raylib_GetTouchY(value unit)
{
    int result = GetTouchY();
    return Val_int(result);
}

value raylib_GetTouchPosition(value index)
{
    Vector2 result = GetTouchPosition((int)Int_val(index));
    return Val_Vector2(result);
}

value raylib_GetTouchPointId(value index)
{
    int result = GetTouchPointId((int)Int_val(index));
    return Val_int(result);
}

value raylib_GetTouchPointCount(value unit)
{
    int result = GetTouchPointCount();
    return Val_int(result);
}

value raylib_SetGesturesEnabled(value flags)
{
    SetGesturesEnabled((unsigned int)Int_val(flags));
    return Val_unit;
}

value raylib_IsGestureDetected(value gesture)
{
    bool result = IsGestureDetected((unsigned int)Int_val(gesture));
    return Val_bool(result);
}

value raylib_GetGestureDetected(value unit)
{
    int result = GetGestureDetected();
    return Val_int(result);
}

value raylib_GetGestureHoldDuration(value unit)
{
    float result = GetGestureHoldDuration();
    return copy_double(result);
}

value raylib_GetGestureDragVector(value unit)
{
    Vector2 result = GetGestureDragVector();
    return Val_Vector2(result);
}

value raylib_GetGestureDragAngle(value unit)
{
    float result = GetGestureDragAngle();
    return copy_double(result);
}

value raylib_GetGesturePinchVector(value unit)
{
    Vector2 result = GetGesturePinchVector();
    return Val_Vector2(result);
}

value raylib_GetGesturePinchAngle(value unit)
{
    float result = GetGesturePinchAngle();
    return copy_double(result);
}

value raylib_UpdateCamera(value camera, value mode)
{
    Camera3D io0 = Camera3D_val(camera);
    UpdateCamera(&io0, (int)Int_val(mode));
    return Val_Camera3D(io0);
}

value raylib_UpdateCameraPro(value camera, value movement, value rotation, value zoom)
{
    Camera3D io0 = Camera3D_val(camera);
    UpdateCameraPro(&io0, Vector3_val(movement), Vector3_val(rotation), (float)Double_val(zoom));
    return Val_Camera3D(io0);
}

value raylib_SetShapesTexture(value texture, value source)
{
    SetShapesTexture(Texture_val(texture), Rectangle_val(source));
    return Val_unit;
}

value raylib_GetShapesTexture(value unit)
{
    Texture result = GetShapesTexture();
    return Val_Texture(result);
}

value raylib_GetShapesTextureRectangle(value unit)
{
    Rectangle result = GetShapesTextureRectangle();
    return Val_Rectangle(result);
}

value raylib_DrawPixel(value posX, value posY, value color)
{
    DrawPixel((int)Int_val(posX), (int)Int_val(posY), Color_of_value(color));
    return Val_unit;
}

value raylib_DrawPixelV(value position, value color)
{
    DrawPixelV(Vector2_val(position), Color_of_value(color));
    return Val_unit;
}

value raylib_DrawLine(value startPosX, value startPosY, value endPosX, value endPosY, value color)
{
    DrawLine((int)Int_val(startPosX), (int)Int_val(startPosY), (int)Int_val(endPosX), (int)Int_val(endPosY), Color_of_value(color));
    return Val_unit;
}

value raylib_DrawLineV(value startPos, value endPos, value color)
{
    DrawLineV(Vector2_val(startPos), Vector2_val(endPos), Color_of_value(color));
    return Val_unit;
}

value raylib_DrawLineEx(value startPos, value endPos, value thick, value color)
{
    DrawLineEx(Vector2_val(startPos), Vector2_val(endPos), (float)Double_val(thick), Color_of_value(color));
    return Val_unit;
}

value raylib_DrawLineStrip(value points, value pointCount, value color)
{
    mlsize_t n0 = Wosize_val(points);
    Vector2 *arr0 = n0 ? (Vector2 *)malloc(n0 * sizeof(Vector2)) : NULL;
    { mlsize_t k; for (k = 0; k < n0; k++) arr0[k] = Vector2_val(Field(points, k)); }
    DrawLineStrip(arr0, (int)Int_val(pointCount), Color_of_value(color));
    free(arr0);
    return Val_unit;
}

value raylib_DrawLineBezier(value startPos, value endPos, value thick, value color)
{
    DrawLineBezier(Vector2_val(startPos), Vector2_val(endPos), (float)Double_val(thick), Color_of_value(color));
    return Val_unit;
}

value raylib_DrawCircle(value centerX, value centerY, value radius, value color)
{
    DrawCircle((int)Int_val(centerX), (int)Int_val(centerY), (float)Double_val(radius), Color_of_value(color));
    return Val_unit;
}

value raylib_DrawCircleSector(value args)
{
    DrawCircleSector(Vector2_val(Field(args, 0)), (float)Double_val(Field(args, 1)), (float)Double_val(Field(args, 2)), (float)Double_val(Field(args, 3)), (int)Int_val(Field(args, 4)), Color_of_value(Field(args, 5)));
    return Val_unit;
}

value raylib_DrawCircleSectorLines(value args)
{
    DrawCircleSectorLines(Vector2_val(Field(args, 0)), (float)Double_val(Field(args, 1)), (float)Double_val(Field(args, 2)), (float)Double_val(Field(args, 3)), (int)Int_val(Field(args, 4)), Color_of_value(Field(args, 5)));
    return Val_unit;
}

value raylib_DrawCircleGradient(value centerX, value centerY, value radius, value inner, value outer)
{
    DrawCircleGradient((int)Int_val(centerX), (int)Int_val(centerY), (float)Double_val(radius), Color_of_value(inner), Color_of_value(outer));
    return Val_unit;
}

value raylib_DrawCircleV(value center, value radius, value color)
{
    DrawCircleV(Vector2_val(center), (float)Double_val(radius), Color_of_value(color));
    return Val_unit;
}

value raylib_DrawCircleLines(value centerX, value centerY, value radius, value color)
{
    DrawCircleLines((int)Int_val(centerX), (int)Int_val(centerY), (float)Double_val(radius), Color_of_value(color));
    return Val_unit;
}

value raylib_DrawCircleLinesV(value center, value radius, value color)
{
    DrawCircleLinesV(Vector2_val(center), (float)Double_val(radius), Color_of_value(color));
    return Val_unit;
}

value raylib_DrawEllipse(value centerX, value centerY, value radiusH, value radiusV, value color)
{
    DrawEllipse((int)Int_val(centerX), (int)Int_val(centerY), (float)Double_val(radiusH), (float)Double_val(radiusV), Color_of_value(color));
    return Val_unit;
}

value raylib_DrawEllipseLines(value centerX, value centerY, value radiusH, value radiusV, value color)
{
    DrawEllipseLines((int)Int_val(centerX), (int)Int_val(centerY), (float)Double_val(radiusH), (float)Double_val(radiusV), Color_of_value(color));
    return Val_unit;
}

value raylib_DrawRing(value args)
{
    DrawRing(Vector2_val(Field(args, 0)), (float)Double_val(Field(args, 1)), (float)Double_val(Field(args, 2)), (float)Double_val(Field(args, 3)), (float)Double_val(Field(args, 4)), (int)Int_val(Field(args, 5)), Color_of_value(Field(args, 6)));
    return Val_unit;
}

value raylib_DrawRingLines(value args)
{
    DrawRingLines(Vector2_val(Field(args, 0)), (float)Double_val(Field(args, 1)), (float)Double_val(Field(args, 2)), (float)Double_val(Field(args, 3)), (float)Double_val(Field(args, 4)), (int)Int_val(Field(args, 5)), Color_of_value(Field(args, 6)));
    return Val_unit;
}

value raylib_DrawRectangle(value posX, value posY, value width, value height, value color)
{
    DrawRectangle((int)Int_val(posX), (int)Int_val(posY), (int)Int_val(width), (int)Int_val(height), Color_of_value(color));
    return Val_unit;
}

value raylib_DrawRectangleV(value position, value size, value color)
{
    DrawRectangleV(Vector2_val(position), Vector2_val(size), Color_of_value(color));
    return Val_unit;
}

value raylib_DrawRectangleRec(value rec, value color)
{
    DrawRectangleRec(Rectangle_val(rec), Color_of_value(color));
    return Val_unit;
}

value raylib_DrawRectanglePro(value rec, value origin, value rotation, value color)
{
    DrawRectanglePro(Rectangle_val(rec), Vector2_val(origin), (float)Double_val(rotation), Color_of_value(color));
    return Val_unit;
}

value raylib_DrawRectangleGradientV(value args)
{
    DrawRectangleGradientV((int)Int_val(Field(args, 0)), (int)Int_val(Field(args, 1)), (int)Int_val(Field(args, 2)), (int)Int_val(Field(args, 3)), Color_of_value(Field(args, 4)), Color_of_value(Field(args, 5)));
    return Val_unit;
}

value raylib_DrawRectangleGradientH(value args)
{
    DrawRectangleGradientH((int)Int_val(Field(args, 0)), (int)Int_val(Field(args, 1)), (int)Int_val(Field(args, 2)), (int)Int_val(Field(args, 3)), Color_of_value(Field(args, 4)), Color_of_value(Field(args, 5)));
    return Val_unit;
}

value raylib_DrawRectangleGradientEx(value rec, value topLeft, value bottomLeft, value topRight, value bottomRight)
{
    DrawRectangleGradientEx(Rectangle_val(rec), Color_of_value(topLeft), Color_of_value(bottomLeft), Color_of_value(topRight), Color_of_value(bottomRight));
    return Val_unit;
}

value raylib_DrawRectangleLines(value posX, value posY, value width, value height, value color)
{
    DrawRectangleLines((int)Int_val(posX), (int)Int_val(posY), (int)Int_val(width), (int)Int_val(height), Color_of_value(color));
    return Val_unit;
}

value raylib_DrawRectangleLinesEx(value rec, value lineThick, value color)
{
    DrawRectangleLinesEx(Rectangle_val(rec), (float)Double_val(lineThick), Color_of_value(color));
    return Val_unit;
}

value raylib_DrawRectangleRounded(value rec, value roundness, value segments, value color)
{
    DrawRectangleRounded(Rectangle_val(rec), (float)Double_val(roundness), (int)Int_val(segments), Color_of_value(color));
    return Val_unit;
}

value raylib_DrawRectangleRoundedLines(value rec, value roundness, value segments, value color)
{
    DrawRectangleRoundedLines(Rectangle_val(rec), (float)Double_val(roundness), (int)Int_val(segments), Color_of_value(color));
    return Val_unit;
}

value raylib_DrawRectangleRoundedLinesEx(value rec, value roundness, value segments, value lineThick, value color)
{
    DrawRectangleRoundedLinesEx(Rectangle_val(rec), (float)Double_val(roundness), (int)Int_val(segments), (float)Double_val(lineThick), Color_of_value(color));
    return Val_unit;
}

value raylib_DrawTriangle(value v1, value v2, value v3, value color)
{
    DrawTriangle(Vector2_val(v1), Vector2_val(v2), Vector2_val(v3), Color_of_value(color));
    return Val_unit;
}

value raylib_DrawTriangleLines(value v1, value v2, value v3, value color)
{
    DrawTriangleLines(Vector2_val(v1), Vector2_val(v2), Vector2_val(v3), Color_of_value(color));
    return Val_unit;
}

value raylib_DrawTriangleFan(value points, value pointCount, value color)
{
    mlsize_t n0 = Wosize_val(points);
    Vector2 *arr0 = n0 ? (Vector2 *)malloc(n0 * sizeof(Vector2)) : NULL;
    { mlsize_t k; for (k = 0; k < n0; k++) arr0[k] = Vector2_val(Field(points, k)); }
    DrawTriangleFan(arr0, (int)Int_val(pointCount), Color_of_value(color));
    free(arr0);
    return Val_unit;
}

value raylib_DrawTriangleStrip(value points, value pointCount, value color)
{
    mlsize_t n0 = Wosize_val(points);
    Vector2 *arr0 = n0 ? (Vector2 *)malloc(n0 * sizeof(Vector2)) : NULL;
    { mlsize_t k; for (k = 0; k < n0; k++) arr0[k] = Vector2_val(Field(points, k)); }
    DrawTriangleStrip(arr0, (int)Int_val(pointCount), Color_of_value(color));
    free(arr0);
    return Val_unit;
}

value raylib_DrawPoly(value center, value sides, value radius, value rotation, value color)
{
    DrawPoly(Vector2_val(center), (int)Int_val(sides), (float)Double_val(radius), (float)Double_val(rotation), Color_of_value(color));
    return Val_unit;
}

value raylib_DrawPolyLines(value center, value sides, value radius, value rotation, value color)
{
    DrawPolyLines(Vector2_val(center), (int)Int_val(sides), (float)Double_val(radius), (float)Double_val(rotation), Color_of_value(color));
    return Val_unit;
}

value raylib_DrawPolyLinesEx(value args)
{
    DrawPolyLinesEx(Vector2_val(Field(args, 0)), (int)Int_val(Field(args, 1)), (float)Double_val(Field(args, 2)), (float)Double_val(Field(args, 3)), (float)Double_val(Field(args, 4)), Color_of_value(Field(args, 5)));
    return Val_unit;
}

value raylib_DrawSplineLinear(value points, value pointCount, value thick, value color)
{
    mlsize_t n0 = Wosize_val(points);
    Vector2 *arr0 = n0 ? (Vector2 *)malloc(n0 * sizeof(Vector2)) : NULL;
    { mlsize_t k; for (k = 0; k < n0; k++) arr0[k] = Vector2_val(Field(points, k)); }
    DrawSplineLinear(arr0, (int)Int_val(pointCount), (float)Double_val(thick), Color_of_value(color));
    free(arr0);
    return Val_unit;
}

value raylib_DrawSplineBasis(value points, value pointCount, value thick, value color)
{
    mlsize_t n0 = Wosize_val(points);
    Vector2 *arr0 = n0 ? (Vector2 *)malloc(n0 * sizeof(Vector2)) : NULL;
    { mlsize_t k; for (k = 0; k < n0; k++) arr0[k] = Vector2_val(Field(points, k)); }
    DrawSplineBasis(arr0, (int)Int_val(pointCount), (float)Double_val(thick), Color_of_value(color));
    free(arr0);
    return Val_unit;
}

value raylib_DrawSplineCatmullRom(value points, value pointCount, value thick, value color)
{
    mlsize_t n0 = Wosize_val(points);
    Vector2 *arr0 = n0 ? (Vector2 *)malloc(n0 * sizeof(Vector2)) : NULL;
    { mlsize_t k; for (k = 0; k < n0; k++) arr0[k] = Vector2_val(Field(points, k)); }
    DrawSplineCatmullRom(arr0, (int)Int_val(pointCount), (float)Double_val(thick), Color_of_value(color));
    free(arr0);
    return Val_unit;
}

value raylib_DrawSplineBezierQuadratic(value points, value pointCount, value thick, value color)
{
    mlsize_t n0 = Wosize_val(points);
    Vector2 *arr0 = n0 ? (Vector2 *)malloc(n0 * sizeof(Vector2)) : NULL;
    { mlsize_t k; for (k = 0; k < n0; k++) arr0[k] = Vector2_val(Field(points, k)); }
    DrawSplineBezierQuadratic(arr0, (int)Int_val(pointCount), (float)Double_val(thick), Color_of_value(color));
    free(arr0);
    return Val_unit;
}

value raylib_DrawSplineBezierCubic(value points, value pointCount, value thick, value color)
{
    mlsize_t n0 = Wosize_val(points);
    Vector2 *arr0 = n0 ? (Vector2 *)malloc(n0 * sizeof(Vector2)) : NULL;
    { mlsize_t k; for (k = 0; k < n0; k++) arr0[k] = Vector2_val(Field(points, k)); }
    DrawSplineBezierCubic(arr0, (int)Int_val(pointCount), (float)Double_val(thick), Color_of_value(color));
    free(arr0);
    return Val_unit;
}

value raylib_DrawSplineSegmentLinear(value p1, value p2, value thick, value color)
{
    DrawSplineSegmentLinear(Vector2_val(p1), Vector2_val(p2), (float)Double_val(thick), Color_of_value(color));
    return Val_unit;
}

value raylib_DrawSplineSegmentBasis(value args)
{
    DrawSplineSegmentBasis(Vector2_val(Field(args, 0)), Vector2_val(Field(args, 1)), Vector2_val(Field(args, 2)), Vector2_val(Field(args, 3)), (float)Double_val(Field(args, 4)), Color_of_value(Field(args, 5)));
    return Val_unit;
}

value raylib_DrawSplineSegmentCatmullRom(value args)
{
    DrawSplineSegmentCatmullRom(Vector2_val(Field(args, 0)), Vector2_val(Field(args, 1)), Vector2_val(Field(args, 2)), Vector2_val(Field(args, 3)), (float)Double_val(Field(args, 4)), Color_of_value(Field(args, 5)));
    return Val_unit;
}

value raylib_DrawSplineSegmentBezierQuadratic(value p1, value c2, value p3, value thick, value color)
{
    DrawSplineSegmentBezierQuadratic(Vector2_val(p1), Vector2_val(c2), Vector2_val(p3), (float)Double_val(thick), Color_of_value(color));
    return Val_unit;
}

value raylib_DrawSplineSegmentBezierCubic(value args)
{
    DrawSplineSegmentBezierCubic(Vector2_val(Field(args, 0)), Vector2_val(Field(args, 1)), Vector2_val(Field(args, 2)), Vector2_val(Field(args, 3)), (float)Double_val(Field(args, 4)), Color_of_value(Field(args, 5)));
    return Val_unit;
}

value raylib_GetSplinePointLinear(value startPos, value endPos, value t)
{
    Vector2 result = GetSplinePointLinear(Vector2_val(startPos), Vector2_val(endPos), (float)Double_val(t));
    return Val_Vector2(result);
}

value raylib_GetSplinePointBasis(value p1, value p2, value p3, value p4, value t)
{
    Vector2 result = GetSplinePointBasis(Vector2_val(p1), Vector2_val(p2), Vector2_val(p3), Vector2_val(p4), (float)Double_val(t));
    return Val_Vector2(result);
}

value raylib_GetSplinePointCatmullRom(value p1, value p2, value p3, value p4, value t)
{
    Vector2 result = GetSplinePointCatmullRom(Vector2_val(p1), Vector2_val(p2), Vector2_val(p3), Vector2_val(p4), (float)Double_val(t));
    return Val_Vector2(result);
}

value raylib_GetSplinePointBezierQuad(value p1, value c2, value p3, value t)
{
    Vector2 result = GetSplinePointBezierQuad(Vector2_val(p1), Vector2_val(c2), Vector2_val(p3), (float)Double_val(t));
    return Val_Vector2(result);
}

value raylib_GetSplinePointBezierCubic(value p1, value c2, value c3, value p4, value t)
{
    Vector2 result = GetSplinePointBezierCubic(Vector2_val(p1), Vector2_val(c2), Vector2_val(c3), Vector2_val(p4), (float)Double_val(t));
    return Val_Vector2(result);
}

value raylib_CheckCollisionRecs(value rec1, value rec2)
{
    bool result = CheckCollisionRecs(Rectangle_val(rec1), Rectangle_val(rec2));
    return Val_bool(result);
}

value raylib_CheckCollisionCircles(value center1, value radius1, value center2, value radius2)
{
    bool result = CheckCollisionCircles(Vector2_val(center1), (float)Double_val(radius1), Vector2_val(center2), (float)Double_val(radius2));
    return Val_bool(result);
}

value raylib_CheckCollisionCircleRec(value center, value radius, value rec)
{
    bool result = CheckCollisionCircleRec(Vector2_val(center), (float)Double_val(radius), Rectangle_val(rec));
    return Val_bool(result);
}

value raylib_CheckCollisionCircleLine(value center, value radius, value p1, value p2)
{
    bool result = CheckCollisionCircleLine(Vector2_val(center), (float)Double_val(radius), Vector2_val(p1), Vector2_val(p2));
    return Val_bool(result);
}

value raylib_CheckCollisionPointRec(value point, value rec)
{
    bool result = CheckCollisionPointRec(Vector2_val(point), Rectangle_val(rec));
    return Val_bool(result);
}

value raylib_CheckCollisionPointCircle(value point, value center, value radius)
{
    bool result = CheckCollisionPointCircle(Vector2_val(point), Vector2_val(center), (float)Double_val(radius));
    return Val_bool(result);
}

value raylib_CheckCollisionPointTriangle(value point, value p1, value p2, value p3)
{
    bool result = CheckCollisionPointTriangle(Vector2_val(point), Vector2_val(p1), Vector2_val(p2), Vector2_val(p3));
    return Val_bool(result);
}

value raylib_CheckCollisionPointLine(value point, value p1, value p2, value threshold)
{
    bool result = CheckCollisionPointLine(Vector2_val(point), Vector2_val(p1), Vector2_val(p2), (int)Int_val(threshold));
    return Val_bool(result);
}

value raylib_CheckCollisionPointPoly(value point, value points, value pointCount)
{
    mlsize_t n1 = Wosize_val(points);
    Vector2 *arr1 = n1 ? (Vector2 *)malloc(n1 * sizeof(Vector2)) : NULL;
    { mlsize_t k; for (k = 0; k < n1; k++) arr1[k] = Vector2_val(Field(points, k)); }
    bool result = CheckCollisionPointPoly(Vector2_val(point), arr1, (int)Int_val(pointCount));
    free(arr1);
    return Val_bool(result);
}

value raylib_CheckCollisionLines(value startPos1, value endPos1, value startPos2, value endPos2, value collisionPoint)
{
    Vector2 io4 = Vector2_val(collisionPoint);
    bool result = CheckCollisionLines(Vector2_val(startPos1), Vector2_val(endPos1), Vector2_val(startPos2), Vector2_val(endPos2), &io4);
    {
        value res;
        Push_roots(r, 2);
        r[0] = Val_bool(result);
        r[1] = Val_Vector2(io4);
        res = alloc_tuple(2);
        Field(res, 0) = r[0];
        Field(res, 1) = r[1];
        Pop_roots();
        return res;
    }
}

value raylib_GetCollisionRec(value rec1, value rec2)
{
    Rectangle result = GetCollisionRec(Rectangle_val(rec1), Rectangle_val(rec2));
    return Val_Rectangle(result);
}

value raylib_LoadImage(value fileName)
{
    Image result = LoadImage((const char *)String_val(fileName));
    return Val_Image(result);
}

value raylib_LoadImageRaw(value fileName, value width, value height, value format, value headerSize)
{
    Image result = LoadImageRaw((const char *)String_val(fileName), (int)Int_val(width), (int)Int_val(height), (int)Int_val(format), (int)Int_val(headerSize));
    return Val_Image(result);
}

value raylib_LoadImageAnim(value fileName, value frames)
{
    int io1 = Int_val(frames);
    Image result = LoadImageAnim((const char *)String_val(fileName), &io1);
    {
        value res;
        Push_roots(r, 2);
        r[0] = Val_Image(result);
        r[1] = Val_int(io1);
        res = alloc_tuple(2);
        Field(res, 0) = r[0];
        Field(res, 1) = r[1];
        Pop_roots();
        return res;
    }
}

value raylib_LoadImageAnimFromMemory(value fileType, value fileData, value dataSize, value frames)
{
    mlsize_t n1 = Wosize_val(fileData);
    unsigned char *arr1 = n1 ? (unsigned char *)malloc(n1 * sizeof(unsigned char)) : NULL;
    { mlsize_t k; for (k = 0; k < n1; k++) arr1[k] = (unsigned char)Int_val(Field(fileData, k)); }
    int io3 = Int_val(frames);
    Image result = LoadImageAnimFromMemory((const char *)String_val(fileType), arr1, (int)Int_val(dataSize), &io3);
    free(arr1);
    {
        value res;
        Push_roots(r, 2);
        r[0] = Val_Image(result);
        r[1] = Val_int(io3);
        res = alloc_tuple(2);
        Field(res, 0) = r[0];
        Field(res, 1) = r[1];
        Pop_roots();
        return res;
    }
}

value raylib_LoadImageFromMemory(value fileType, value fileData, value dataSize)
{
    mlsize_t n1 = Wosize_val(fileData);
    unsigned char *arr1 = n1 ? (unsigned char *)malloc(n1 * sizeof(unsigned char)) : NULL;
    { mlsize_t k; for (k = 0; k < n1; k++) arr1[k] = (unsigned char)Int_val(Field(fileData, k)); }
    Image result = LoadImageFromMemory((const char *)String_val(fileType), arr1, (int)Int_val(dataSize));
    free(arr1);
    return Val_Image(result);
}

value raylib_LoadImageFromTexture(value texture)
{
    Image result = LoadImageFromTexture(Texture_val(texture));
    return Val_Image(result);
}

value raylib_LoadImageFromScreen(value unit)
{
    Image result = LoadImageFromScreen();
    return Val_Image(result);
}

value raylib_IsImageValid(value image)
{
    bool result = IsImageValid(Image_val(image));
    return Val_bool(result);
}

value raylib_UnloadImage(value image)
{
    UnloadImage(Image_val(image));
    return Val_unit;
}

value raylib_ExportImage(value image, value fileName)
{
    bool result = ExportImage(Image_val(image), (const char *)String_val(fileName));
    return Val_bool(result);
}

value raylib_ExportImageToMemory(value image, value fileType, value fileSize)
{
    int io2 = Int_val(fileSize);
    unsigned char* result = ExportImageToMemory(Image_val(image), (const char *)String_val(fileType), &io2);
    {
        value res;
        Push_roots(r, 2);
        r[0] = Val_PtrUChar(result);
        r[1] = Val_int(io2);
        res = alloc_tuple(2);
        Field(res, 0) = r[0];
        Field(res, 1) = r[1];
        Pop_roots();
        return res;
    }
}

value raylib_ExportImageAsCode(value image, value fileName)
{
    bool result = ExportImageAsCode(Image_val(image), (const char *)String_val(fileName));
    return Val_bool(result);
}

value raylib_GenImageColor(value width, value height, value color)
{
    Image result = GenImageColor((int)Int_val(width), (int)Int_val(height), Color_of_value(color));
    return Val_Image(result);
}

value raylib_GenImageGradientLinear(value width, value height, value direction, value start, value end)
{
    Image result = GenImageGradientLinear((int)Int_val(width), (int)Int_val(height), (int)Int_val(direction), Color_of_value(start), Color_of_value(end));
    return Val_Image(result);
}

value raylib_GenImageGradientRadial(value width, value height, value density, value inner, value outer)
{
    Image result = GenImageGradientRadial((int)Int_val(width), (int)Int_val(height), (float)Double_val(density), Color_of_value(inner), Color_of_value(outer));
    return Val_Image(result);
}

value raylib_GenImageGradientSquare(value width, value height, value density, value inner, value outer)
{
    Image result = GenImageGradientSquare((int)Int_val(width), (int)Int_val(height), (float)Double_val(density), Color_of_value(inner), Color_of_value(outer));
    return Val_Image(result);
}

value raylib_GenImageChecked(value args)
{
    Image result = GenImageChecked((int)Int_val(Field(args, 0)), (int)Int_val(Field(args, 1)), (int)Int_val(Field(args, 2)), (int)Int_val(Field(args, 3)), Color_of_value(Field(args, 4)), Color_of_value(Field(args, 5)));
    return Val_Image(result);
}

value raylib_GenImageWhiteNoise(value width, value height, value factor)
{
    Image result = GenImageWhiteNoise((int)Int_val(width), (int)Int_val(height), (float)Double_val(factor));
    return Val_Image(result);
}

value raylib_GenImagePerlinNoise(value width, value height, value offsetX, value offsetY, value scale)
{
    Image result = GenImagePerlinNoise((int)Int_val(width), (int)Int_val(height), (int)Int_val(offsetX), (int)Int_val(offsetY), (float)Double_val(scale));
    return Val_Image(result);
}

value raylib_GenImageCellular(value width, value height, value tileSize)
{
    Image result = GenImageCellular((int)Int_val(width), (int)Int_val(height), (int)Int_val(tileSize));
    return Val_Image(result);
}

value raylib_GenImageText(value width, value height, value text)
{
    Image result = GenImageText((int)Int_val(width), (int)Int_val(height), (const char *)String_val(text));
    return Val_Image(result);
}

value raylib_ImageCopy(value image)
{
    Image result = ImageCopy(Image_val(image));
    return Val_Image(result);
}

value raylib_ImageFromImage(value image, value rec)
{
    Image result = ImageFromImage(Image_val(image), Rectangle_val(rec));
    return Val_Image(result);
}

value raylib_ImageFromChannel(value image, value selectedChannel)
{
    Image result = ImageFromChannel(Image_val(image), (int)Int_val(selectedChannel));
    return Val_Image(result);
}

value raylib_ImageText(value text, value fontSize, value color)
{
    Image result = ImageText((const char *)String_val(text), (int)Int_val(fontSize), Color_of_value(color));
    return Val_Image(result);
}

value raylib_ImageTextEx(value font, value text, value fontSize, value spacing, value tint)
{
    Image result = ImageTextEx(Font_val(font), (const char *)String_val(text), (float)Double_val(fontSize), (float)Double_val(spacing), Color_of_value(tint));
    return Val_Image(result);
}

value raylib_ImageFormat(value image, value newFormat)
{
    Image io0 = Image_val(image);
    ImageFormat(&io0, (int)Int_val(newFormat));
    return Val_Image(io0);
}

value raylib_ImageToPOT(value image, value fill)
{
    Image io0 = Image_val(image);
    ImageToPOT(&io0, Color_of_value(fill));
    return Val_Image(io0);
}

value raylib_ImageCrop(value image, value crop)
{
    Image io0 = Image_val(image);
    ImageCrop(&io0, Rectangle_val(crop));
    return Val_Image(io0);
}

value raylib_ImageAlphaCrop(value image, value threshold)
{
    Image io0 = Image_val(image);
    ImageAlphaCrop(&io0, (float)Double_val(threshold));
    return Val_Image(io0);
}

value raylib_ImageAlphaClear(value image, value color, value threshold)
{
    Image io0 = Image_val(image);
    ImageAlphaClear(&io0, Color_of_value(color), (float)Double_val(threshold));
    return Val_Image(io0);
}

value raylib_ImageAlphaMask(value image, value alphaMask)
{
    Image io0 = Image_val(image);
    ImageAlphaMask(&io0, Image_val(alphaMask));
    return Val_Image(io0);
}

value raylib_ImageAlphaPremultiply(value image)
{
    Image io0 = Image_val(image);
    ImageAlphaPremultiply(&io0);
    return Val_Image(io0);
}

value raylib_ImageBlurGaussian(value image, value blurSize)
{
    Image io0 = Image_val(image);
    ImageBlurGaussian(&io0, (int)Int_val(blurSize));
    return Val_Image(io0);
}

value raylib_ImageKernelConvolution(value image, value kernel, value kernelSize)
{
    Image io0 = Image_val(image);
    mlsize_t n1 = Wosize_val(kernel);
    float *arr1 = n1 ? (float *)malloc(n1 * sizeof(float)) : NULL;
    { mlsize_t k; for (k = 0; k < n1; k++) arr1[k] = (float)Double_val(Field(kernel, k)); }
    ImageKernelConvolution(&io0, arr1, (int)Int_val(kernelSize));
    free(arr1);
    return Val_Image(io0);
}

value raylib_ImageResize(value image, value newWidth, value newHeight)
{
    Image io0 = Image_val(image);
    ImageResize(&io0, (int)Int_val(newWidth), (int)Int_val(newHeight));
    return Val_Image(io0);
}

value raylib_ImageResizeNN(value image, value newWidth, value newHeight)
{
    Image io0 = Image_val(image);
    ImageResizeNN(&io0, (int)Int_val(newWidth), (int)Int_val(newHeight));
    return Val_Image(io0);
}

value raylib_ImageResizeCanvas(value args)
{
    Image io0 = Image_val(Field(args, 0));
    ImageResizeCanvas(&io0, (int)Int_val(Field(args, 1)), (int)Int_val(Field(args, 2)), (int)Int_val(Field(args, 3)), (int)Int_val(Field(args, 4)), Color_of_value(Field(args, 5)));
    return Val_Image(io0);
}

value raylib_ImageMipmaps(value image)
{
    Image io0 = Image_val(image);
    ImageMipmaps(&io0);
    return Val_Image(io0);
}

value raylib_ImageDither(value image, value rBpp, value gBpp, value bBpp, value aBpp)
{
    Image io0 = Image_val(image);
    ImageDither(&io0, (int)Int_val(rBpp), (int)Int_val(gBpp), (int)Int_val(bBpp), (int)Int_val(aBpp));
    return Val_Image(io0);
}

value raylib_ImageFlipVertical(value image)
{
    Image io0 = Image_val(image);
    ImageFlipVertical(&io0);
    return Val_Image(io0);
}

value raylib_ImageFlipHorizontal(value image)
{
    Image io0 = Image_val(image);
    ImageFlipHorizontal(&io0);
    return Val_Image(io0);
}

value raylib_ImageRotate(value image, value degrees)
{
    Image io0 = Image_val(image);
    ImageRotate(&io0, (int)Int_val(degrees));
    return Val_Image(io0);
}

value raylib_ImageRotateCW(value image)
{
    Image io0 = Image_val(image);
    ImageRotateCW(&io0);
    return Val_Image(io0);
}

value raylib_ImageRotateCCW(value image)
{
    Image io0 = Image_val(image);
    ImageRotateCCW(&io0);
    return Val_Image(io0);
}

value raylib_ImageColorTint(value image, value color)
{
    Image io0 = Image_val(image);
    ImageColorTint(&io0, Color_of_value(color));
    return Val_Image(io0);
}

value raylib_ImageColorInvert(value image)
{
    Image io0 = Image_val(image);
    ImageColorInvert(&io0);
    return Val_Image(io0);
}

value raylib_ImageColorGrayscale(value image)
{
    Image io0 = Image_val(image);
    ImageColorGrayscale(&io0);
    return Val_Image(io0);
}

value raylib_ImageColorContrast(value image, value contrast)
{
    Image io0 = Image_val(image);
    ImageColorContrast(&io0, (float)Double_val(contrast));
    return Val_Image(io0);
}

value raylib_ImageColorBrightness(value image, value brightness)
{
    Image io0 = Image_val(image);
    ImageColorBrightness(&io0, (int)Int_val(brightness));
    return Val_Image(io0);
}

value raylib_ImageColorReplace(value image, value color, value replace)
{
    Image io0 = Image_val(image);
    ImageColorReplace(&io0, Color_of_value(color), Color_of_value(replace));
    return Val_Image(io0);
}

value raylib_LoadImageColors(value image)
{
    Color* result = LoadImageColors(Image_val(image));
    return Val_PtrColor(result);
}

value raylib_LoadImagePalette(value image, value maxPaletteSize, value colorCount)
{
    int io2 = Int_val(colorCount);
    Color* result = LoadImagePalette(Image_val(image), (int)Int_val(maxPaletteSize), &io2);
    {
        value res;
        Push_roots(r, 2);
        r[0] = Val_PtrColor(result);
        r[1] = Val_int(io2);
        res = alloc_tuple(2);
        Field(res, 0) = r[0];
        Field(res, 1) = r[1];
        Pop_roots();
        return res;
    }
}

value raylib_UnloadImageColors(value colors)
{
    UnloadImageColors(PtrColor_val(colors));
    return Val_unit;
}

value raylib_UnloadImagePalette(value colors)
{
    UnloadImagePalette(PtrColor_val(colors));
    return Val_unit;
}

value raylib_GetImageAlphaBorder(value image, value threshold)
{
    Rectangle result = GetImageAlphaBorder(Image_val(image), (float)Double_val(threshold));
    return Val_Rectangle(result);
}

value raylib_GetImageColor(value image, value x, value y)
{
    Color result = GetImageColor(Image_val(image), (int)Int_val(x), (int)Int_val(y));
    return Val_color(result);
}

value raylib_ImageClearBackground(value dst, value color)
{
    Image io0 = Image_val(dst);
    ImageClearBackground(&io0, Color_of_value(color));
    return Val_Image(io0);
}

value raylib_ImageDrawPixel(value dst, value posX, value posY, value color)
{
    Image io0 = Image_val(dst);
    ImageDrawPixel(&io0, (int)Int_val(posX), (int)Int_val(posY), Color_of_value(color));
    return Val_Image(io0);
}

value raylib_ImageDrawPixelV(value dst, value position, value color)
{
    Image io0 = Image_val(dst);
    ImageDrawPixelV(&io0, Vector2_val(position), Color_of_value(color));
    return Val_Image(io0);
}

value raylib_ImageDrawLine(value args)
{
    Image io0 = Image_val(Field(args, 0));
    ImageDrawLine(&io0, (int)Int_val(Field(args, 1)), (int)Int_val(Field(args, 2)), (int)Int_val(Field(args, 3)), (int)Int_val(Field(args, 4)), Color_of_value(Field(args, 5)));
    return Val_Image(io0);
}

value raylib_ImageDrawLineV(value dst, value start, value end, value color)
{
    Image io0 = Image_val(dst);
    ImageDrawLineV(&io0, Vector2_val(start), Vector2_val(end), Color_of_value(color));
    return Val_Image(io0);
}

value raylib_ImageDrawLineEx(value dst, value start, value end, value thick, value color)
{
    Image io0 = Image_val(dst);
    ImageDrawLineEx(&io0, Vector2_val(start), Vector2_val(end), (int)Int_val(thick), Color_of_value(color));
    return Val_Image(io0);
}

value raylib_ImageDrawCircle(value dst, value centerX, value centerY, value radius, value color)
{
    Image io0 = Image_val(dst);
    ImageDrawCircle(&io0, (int)Int_val(centerX), (int)Int_val(centerY), (int)Int_val(radius), Color_of_value(color));
    return Val_Image(io0);
}

value raylib_ImageDrawCircleV(value dst, value center, value radius, value color)
{
    Image io0 = Image_val(dst);
    ImageDrawCircleV(&io0, Vector2_val(center), (int)Int_val(radius), Color_of_value(color));
    return Val_Image(io0);
}

value raylib_ImageDrawCircleLines(value dst, value centerX, value centerY, value radius, value color)
{
    Image io0 = Image_val(dst);
    ImageDrawCircleLines(&io0, (int)Int_val(centerX), (int)Int_val(centerY), (int)Int_val(radius), Color_of_value(color));
    return Val_Image(io0);
}

value raylib_ImageDrawCircleLinesV(value dst, value center, value radius, value color)
{
    Image io0 = Image_val(dst);
    ImageDrawCircleLinesV(&io0, Vector2_val(center), (int)Int_val(radius), Color_of_value(color));
    return Val_Image(io0);
}

value raylib_ImageDrawRectangle(value args)
{
    Image io0 = Image_val(Field(args, 0));
    ImageDrawRectangle(&io0, (int)Int_val(Field(args, 1)), (int)Int_val(Field(args, 2)), (int)Int_val(Field(args, 3)), (int)Int_val(Field(args, 4)), Color_of_value(Field(args, 5)));
    return Val_Image(io0);
}

value raylib_ImageDrawRectangleV(value dst, value position, value size, value color)
{
    Image io0 = Image_val(dst);
    ImageDrawRectangleV(&io0, Vector2_val(position), Vector2_val(size), Color_of_value(color));
    return Val_Image(io0);
}

value raylib_ImageDrawRectangleRec(value dst, value rec, value color)
{
    Image io0 = Image_val(dst);
    ImageDrawRectangleRec(&io0, Rectangle_val(rec), Color_of_value(color));
    return Val_Image(io0);
}

value raylib_ImageDrawRectangleLines(value dst, value rec, value thick, value color)
{
    Image io0 = Image_val(dst);
    ImageDrawRectangleLines(&io0, Rectangle_val(rec), (int)Int_val(thick), Color_of_value(color));
    return Val_Image(io0);
}

value raylib_ImageDrawTriangle(value dst, value v1, value v2, value v3, value color)
{
    Image io0 = Image_val(dst);
    ImageDrawTriangle(&io0, Vector2_val(v1), Vector2_val(v2), Vector2_val(v3), Color_of_value(color));
    return Val_Image(io0);
}

value raylib_ImageDrawTriangleEx(value args)
{
    Image io0 = Image_val(Field(args, 0));
    ImageDrawTriangleEx(&io0, Vector2_val(Field(args, 1)), Vector2_val(Field(args, 2)), Vector2_val(Field(args, 3)), Color_of_value(Field(args, 4)), Color_of_value(Field(args, 5)), Color_of_value(Field(args, 6)));
    return Val_Image(io0);
}

value raylib_ImageDrawTriangleLines(value dst, value v1, value v2, value v3, value color)
{
    Image io0 = Image_val(dst);
    ImageDrawTriangleLines(&io0, Vector2_val(v1), Vector2_val(v2), Vector2_val(v3), Color_of_value(color));
    return Val_Image(io0);
}

value raylib_ImageDrawTriangleFan(value dst, value points, value pointCount, value color)
{
    Image io0 = Image_val(dst);
    ImageDrawTriangleFan(&io0, PtrVector2_val(points), (int)Int_val(pointCount), Color_of_value(color));
    return Val_Image(io0);
}

value raylib_ImageDrawTriangleStrip(value dst, value points, value pointCount, value color)
{
    Image io0 = Image_val(dst);
    ImageDrawTriangleStrip(&io0, PtrVector2_val(points), (int)Int_val(pointCount), Color_of_value(color));
    return Val_Image(io0);
}

value raylib_ImageDraw(value dst, value src, value srcRec, value dstRec, value tint)
{
    Image io0 = Image_val(dst);
    ImageDraw(&io0, Image_val(src), Rectangle_val(srcRec), Rectangle_val(dstRec), Color_of_value(tint));
    return Val_Image(io0);
}

value raylib_ImageDrawText(value args)
{
    Image io0 = Image_val(Field(args, 0));
    ImageDrawText(&io0, (const char *)String_val(Field(args, 1)), (int)Int_val(Field(args, 2)), (int)Int_val(Field(args, 3)), (int)Int_val(Field(args, 4)), Color_of_value(Field(args, 5)));
    return Val_Image(io0);
}

value raylib_ImageDrawTextEx(value args)
{
    Image io0 = Image_val(Field(args, 0));
    ImageDrawTextEx(&io0, Font_val(Field(args, 1)), (const char *)String_val(Field(args, 2)), Vector2_val(Field(args, 3)), (float)Double_val(Field(args, 4)), (float)Double_val(Field(args, 5)), Color_of_value(Field(args, 6)));
    return Val_Image(io0);
}

value raylib_LoadTexture(value fileName)
{
    Texture result = LoadTexture((const char *)String_val(fileName));
    return Val_Texture(result);
}

value raylib_LoadTextureFromImage(value image)
{
    Texture result = LoadTextureFromImage(Image_val(image));
    return Val_Texture(result);
}

value raylib_LoadTextureCubemap(value image, value layout)
{
    Texture result = LoadTextureCubemap(Image_val(image), (int)Int_val(layout));
    return Val_Texture(result);
}

value raylib_LoadRenderTexture(value width, value height)
{
    RenderTexture result = LoadRenderTexture((int)Int_val(width), (int)Int_val(height));
    return Val_RenderTexture(result);
}

value raylib_IsTextureValid(value texture)
{
    bool result = IsTextureValid(Texture_val(texture));
    return Val_bool(result);
}

value raylib_UnloadTexture(value texture)
{
    UnloadTexture(Texture_val(texture));
    return Val_unit;
}

value raylib_IsRenderTextureValid(value target)
{
    bool result = IsRenderTextureValid(RenderTexture_val(target));
    return Val_bool(result);
}

value raylib_UnloadRenderTexture(value target)
{
    UnloadRenderTexture(RenderTexture_val(target));
    return Val_unit;
}

value raylib_UpdateTexture(value texture, value pixels)
{
    UpdateTexture(Texture_val(texture), PtrVoid_val(pixels));
    return Val_unit;
}

value raylib_UpdateTextureRec(value texture, value rec, value pixels)
{
    UpdateTextureRec(Texture_val(texture), Rectangle_val(rec), PtrVoid_val(pixels));
    return Val_unit;
}

value raylib_GenTextureMipmaps(value texture)
{
    Texture io0 = Texture_val(texture);
    GenTextureMipmaps(&io0);
    return Val_Texture(io0);
}

value raylib_SetTextureFilter(value texture, value filter)
{
    SetTextureFilter(Texture_val(texture), (int)Int_val(filter));
    return Val_unit;
}

value raylib_SetTextureWrap(value texture, value wrap)
{
    SetTextureWrap(Texture_val(texture), (int)Int_val(wrap));
    return Val_unit;
}

value raylib_DrawTexture(value texture, value posX, value posY, value tint)
{
    DrawTexture(Texture_val(texture), (int)Int_val(posX), (int)Int_val(posY), Color_of_value(tint));
    return Val_unit;
}

value raylib_DrawTextureV(value texture, value position, value tint)
{
    DrawTextureV(Texture_val(texture), Vector2_val(position), Color_of_value(tint));
    return Val_unit;
}

value raylib_DrawTextureEx(value texture, value position, value rotation, value scale, value tint)
{
    DrawTextureEx(Texture_val(texture), Vector2_val(position), (float)Double_val(rotation), (float)Double_val(scale), Color_of_value(tint));
    return Val_unit;
}

value raylib_DrawTextureRec(value texture, value source, value position, value tint)
{
    DrawTextureRec(Texture_val(texture), Rectangle_val(source), Vector2_val(position), Color_of_value(tint));
    return Val_unit;
}

value raylib_DrawTexturePro(value args)
{
    DrawTexturePro(Texture_val(Field(args, 0)), Rectangle_val(Field(args, 1)), Rectangle_val(Field(args, 2)), Vector2_val(Field(args, 3)), (float)Double_val(Field(args, 4)), Color_of_value(Field(args, 5)));
    return Val_unit;
}

value raylib_DrawTextureNPatch(value args)
{
    DrawTextureNPatch(Texture_val(Field(args, 0)), NPatchInfo_val(Field(args, 1)), Rectangle_val(Field(args, 2)), Vector2_val(Field(args, 3)), (float)Double_val(Field(args, 4)), Color_of_value(Field(args, 5)));
    return Val_unit;
}

value raylib_ColorIsEqual(value col1, value col2)
{
    bool result = ColorIsEqual(Color_of_value(col1), Color_of_value(col2));
    return Val_bool(result);
}

value raylib_Fade(value color, value alpha)
{
    Color result = Fade(Color_of_value(color), (float)Double_val(alpha));
    return Val_color(result);
}

value raylib_ColorToInt(value color)
{
    int result = ColorToInt(Color_of_value(color));
    return Val_int(result);
}

value raylib_ColorNormalize(value color)
{
    Vector4 result = ColorNormalize(Color_of_value(color));
    return Val_Vector4(result);
}

value raylib_ColorFromNormalized(value normalized)
{
    Color result = ColorFromNormalized(Vector4_val(normalized));
    return Val_color(result);
}

value raylib_ColorToHSV(value color)
{
    Vector3 result = ColorToHSV(Color_of_value(color));
    return Val_Vector3(result);
}

value raylib_ColorFromHSV(value hue, value saturation, value value_)
{
    Color result = ColorFromHSV((float)Double_val(hue), (float)Double_val(saturation), (float)Double_val(value_));
    return Val_color(result);
}

value raylib_ColorTint(value color, value tint)
{
    Color result = ColorTint(Color_of_value(color), Color_of_value(tint));
    return Val_color(result);
}

value raylib_ColorBrightness(value color, value factor)
{
    Color result = ColorBrightness(Color_of_value(color), (float)Double_val(factor));
    return Val_color(result);
}

value raylib_ColorContrast(value color, value contrast)
{
    Color result = ColorContrast(Color_of_value(color), (float)Double_val(contrast));
    return Val_color(result);
}

value raylib_ColorAlpha(value color, value alpha)
{
    Color result = ColorAlpha(Color_of_value(color), (float)Double_val(alpha));
    return Val_color(result);
}

value raylib_ColorAlphaBlend(value dst, value src, value tint)
{
    Color result = ColorAlphaBlend(Color_of_value(dst), Color_of_value(src), Color_of_value(tint));
    return Val_color(result);
}

value raylib_ColorLerp(value color1, value color2, value factor)
{
    Color result = ColorLerp(Color_of_value(color1), Color_of_value(color2), (float)Double_val(factor));
    return Val_color(result);
}

value raylib_GetColor(value hexValue)
{
    Color result = GetColor((unsigned int)Int_val(hexValue));
    return Val_color(result);
}

value raylib_GetPixelColor(value srcPtr, value format)
{
    Color result = GetPixelColor(PtrVoid_val(srcPtr), (int)Int_val(format));
    return Val_color(result);
}

value raylib_SetPixelColor(value dstPtr, value color, value format)
{
    SetPixelColor(PtrVoid_val(dstPtr), Color_of_value(color), (int)Int_val(format));
    return Val_unit;
}

value raylib_GetPixelDataSize(value width, value height, value format)
{
    int result = GetPixelDataSize((int)Int_val(width), (int)Int_val(height), (int)Int_val(format));
    return Val_int(result);
}

value raylib_GetFontDefault(value unit)
{
    Font result = GetFontDefault();
    return Val_Font(result);
}

value raylib_LoadFont(value fileName)
{
    Font result = LoadFont((const char *)String_val(fileName));
    return Val_Font(result);
}

value raylib_LoadFontEx(value fileName, value fontSize, value codepoints, value codepointCount)
{
    Font result = LoadFontEx((const char *)String_val(fileName), (int)Int_val(fontSize), PtrInt_val(codepoints), (int)Int_val(codepointCount));
    return Val_Font(result);
}

value raylib_LoadFontFromImage(value image, value key, value firstChar)
{
    Font result = LoadFontFromImage(Image_val(image), Color_of_value(key), (int)Int_val(firstChar));
    return Val_Font(result);
}

value raylib_LoadFontFromMemory(value args)
{
    mlsize_t n1 = Wosize_val(Field(args, 1));
    unsigned char *arr1 = n1 ? (unsigned char *)malloc(n1 * sizeof(unsigned char)) : NULL;
    { mlsize_t k; for (k = 0; k < n1; k++) arr1[k] = (unsigned char)Int_val(Field(Field(args, 1), k)); }
    Font result = LoadFontFromMemory((const char *)String_val(Field(args, 0)), arr1, (int)Int_val(Field(args, 2)), (int)Int_val(Field(args, 3)), PtrInt_val(Field(args, 4)), (int)Int_val(Field(args, 5)));
    free(arr1);
    return Val_Font(result);
}

value raylib_IsFontValid(value font)
{
    bool result = IsFontValid(Font_val(font));
    return Val_bool(result);
}

value raylib_LoadFontData(value args)
{
    mlsize_t n0 = Wosize_val(Field(args, 0));
    unsigned char *arr0 = n0 ? (unsigned char *)malloc(n0 * sizeof(unsigned char)) : NULL;
    { mlsize_t k; for (k = 0; k < n0; k++) arr0[k] = (unsigned char)Int_val(Field(Field(args, 0), k)); }
    GlyphInfo* result = LoadFontData(arr0, (int)Int_val(Field(args, 1)), (int)Int_val(Field(args, 2)), PtrInt_val(Field(args, 3)), (int)Int_val(Field(args, 4)), (int)Int_val(Field(args, 5)));
    free(arr0);
    return Val_PtrGlyphInfo(result);
}

value raylib_GenImageFontAtlas(value args)
{
    mlsize_t n0 = Wosize_val(Field(args, 0));
    GlyphInfo *arr0 = n0 ? (GlyphInfo *)malloc(n0 * sizeof(GlyphInfo)) : NULL;
    { mlsize_t k; for (k = 0; k < n0; k++) arr0[k] = GlyphInfo_val(Field(Field(args, 0), k)); }
    Image result = GenImageFontAtlas(arr0, PtrVoid_val(Field(args, 1)), (int)Int_val(Field(args, 2)), (int)Int_val(Field(args, 3)), (int)Int_val(Field(args, 4)), (int)Int_val(Field(args, 5)));
    free(arr0);
    return Val_Image(result);
}

value raylib_UnloadFontData(value glyphs, value glyphCount)
{
    UnloadFontData(PtrGlyphInfo_val(glyphs), (int)Int_val(glyphCount));
    return Val_unit;
}

value raylib_UnloadFont(value font)
{
    UnloadFont(Font_val(font));
    return Val_unit;
}

value raylib_ExportFontAsCode(value font, value fileName)
{
    bool result = ExportFontAsCode(Font_val(font), (const char *)String_val(fileName));
    return Val_bool(result);
}

value raylib_DrawFPS(value posX, value posY)
{
    DrawFPS((int)Int_val(posX), (int)Int_val(posY));
    return Val_unit;
}

value raylib_DrawText(value text, value posX, value posY, value fontSize, value color)
{
    DrawText((const char *)String_val(text), (int)Int_val(posX), (int)Int_val(posY), (int)Int_val(fontSize), Color_of_value(color));
    return Val_unit;
}

value raylib_DrawTextEx(value args)
{
    DrawTextEx(Font_val(Field(args, 0)), (const char *)String_val(Field(args, 1)), Vector2_val(Field(args, 2)), (float)Double_val(Field(args, 3)), (float)Double_val(Field(args, 4)), Color_of_value(Field(args, 5)));
    return Val_unit;
}

value raylib_DrawTextPro(value args)
{
    DrawTextPro(Font_val(Field(args, 0)), (const char *)String_val(Field(args, 1)), Vector2_val(Field(args, 2)), Vector2_val(Field(args, 3)), (float)Double_val(Field(args, 4)), (float)Double_val(Field(args, 5)), (float)Double_val(Field(args, 6)), Color_of_value(Field(args, 7)));
    return Val_unit;
}

value raylib_DrawTextCodepoint(value font, value codepoint, value position, value fontSize, value tint)
{
    DrawTextCodepoint(Font_val(font), (int)Int_val(codepoint), Vector2_val(position), (float)Double_val(fontSize), Color_of_value(tint));
    return Val_unit;
}

value raylib_DrawTextCodepoints(value args)
{
    mlsize_t n1 = Wosize_val(Field(args, 1));
    int *arr1 = n1 ? (int *)malloc(n1 * sizeof(int)) : NULL;
    { mlsize_t k; for (k = 0; k < n1; k++) arr1[k] = (int)Int_val(Field(Field(args, 1), k)); }
    DrawTextCodepoints(Font_val(Field(args, 0)), arr1, (int)Int_val(Field(args, 2)), Vector2_val(Field(args, 3)), (float)Double_val(Field(args, 4)), (float)Double_val(Field(args, 5)), Color_of_value(Field(args, 6)));
    free(arr1);
    return Val_unit;
}

value raylib_SetTextLineSpacing(value spacing)
{
    SetTextLineSpacing((int)Int_val(spacing));
    return Val_unit;
}

value raylib_MeasureText(value text, value fontSize)
{
    int result = MeasureText((const char *)String_val(text), (int)Int_val(fontSize));
    return Val_int(result);
}

value raylib_MeasureTextEx(value font, value text, value fontSize, value spacing)
{
    Vector2 result = MeasureTextEx(Font_val(font), (const char *)String_val(text), (float)Double_val(fontSize), (float)Double_val(spacing));
    return Val_Vector2(result);
}

value raylib_GetGlyphIndex(value font, value codepoint)
{
    int result = GetGlyphIndex(Font_val(font), (int)Int_val(codepoint));
    return Val_int(result);
}

value raylib_GetGlyphInfo(value font, value codepoint)
{
    GlyphInfo result = GetGlyphInfo(Font_val(font), (int)Int_val(codepoint));
    return Val_GlyphInfo(result);
}

value raylib_GetGlyphAtlasRec(value font, value codepoint)
{
    Rectangle result = GetGlyphAtlasRec(Font_val(font), (int)Int_val(codepoint));
    return Val_Rectangle(result);
}

value raylib_LoadUTF8(value codepoints, value length)
{
    mlsize_t n0 = Wosize_val(codepoints);
    int *arr0 = n0 ? (int *)malloc(n0 * sizeof(int)) : NULL;
    { mlsize_t k; for (k = 0; k < n0; k++) arr0[k] = (int)Int_val(Field(codepoints, k)); }
    char* result = LoadUTF8(arr0, (int)Int_val(length));
    free(arr0);
    return Val_PtrChar(result);
}

value raylib_UnloadUTF8(value text)
{
    UnloadUTF8(PtrChar_val(text));
    return Val_unit;
}

value raylib_LoadCodepoints(value text, value count)
{
    int io1 = Int_val(count);
    int* result = LoadCodepoints((const char *)String_val(text), &io1);
    {
        value res;
        Push_roots(r, 2);
        r[0] = Val_PtrInt(result);
        r[1] = Val_int(io1);
        res = alloc_tuple(2);
        Field(res, 0) = r[0];
        Field(res, 1) = r[1];
        Pop_roots();
        return res;
    }
}

value raylib_UnloadCodepoints(value codepoints)
{
    UnloadCodepoints(PtrInt_val(codepoints));
    return Val_unit;
}

value raylib_GetCodepointCount(value text)
{
    int result = GetCodepointCount((const char *)String_val(text));
    return Val_int(result);
}

value raylib_GetCodepoint(value text, value codepointSize)
{
    int io1 = Int_val(codepointSize);
    int result = GetCodepoint((const char *)String_val(text), &io1);
    {
        value res;
        Push_roots(r, 2);
        r[0] = Val_int(result);
        r[1] = Val_int(io1);
        res = alloc_tuple(2);
        Field(res, 0) = r[0];
        Field(res, 1) = r[1];
        Pop_roots();
        return res;
    }
}

value raylib_GetCodepointNext(value text, value codepointSize)
{
    int io1 = Int_val(codepointSize);
    int result = GetCodepointNext((const char *)String_val(text), &io1);
    {
        value res;
        Push_roots(r, 2);
        r[0] = Val_int(result);
        r[1] = Val_int(io1);
        res = alloc_tuple(2);
        Field(res, 0) = r[0];
        Field(res, 1) = r[1];
        Pop_roots();
        return res;
    }
}

value raylib_GetCodepointPrevious(value text, value codepointSize)
{
    int io1 = Int_val(codepointSize);
    int result = GetCodepointPrevious((const char *)String_val(text), &io1);
    {
        value res;
        Push_roots(r, 2);
        r[0] = Val_int(result);
        r[1] = Val_int(io1);
        res = alloc_tuple(2);
        Field(res, 0) = r[0];
        Field(res, 1) = r[1];
        Pop_roots();
        return res;
    }
}

value raylib_CodepointToUTF8(value codepoint, value utf8Size)
{
    int io1 = Int_val(utf8Size);
    const char * result = CodepointToUTF8((int)Int_val(codepoint), &io1);
    {
        value res;
        Push_roots(r, 2);
        r[0] = Val_string(result);
        r[1] = Val_int(io1);
        res = alloc_tuple(2);
        Field(res, 0) = r[0];
        Field(res, 1) = r[1];
        Pop_roots();
        return res;
    }
}

value raylib_TextCopy(value dst, value src)
{
    int result = TextCopy(PtrChar_val(dst), (const char *)String_val(src));
    return Val_int(result);
}

value raylib_TextIsEqual(value text1, value text2)
{
    bool result = TextIsEqual((const char *)String_val(text1), (const char *)String_val(text2));
    return Val_bool(result);
}

value raylib_TextLength(value text)
{
    unsigned int result = TextLength((const char *)String_val(text));
    return Val_int(result);
}

/*
value raylib_TextFormat(value text)
{
    const char * result = TextFormat((const char *)String_val(text));
    return Val_string(result);
}
*/

value raylib_TextSubtext(value text, value position, value length)
{
    const char * result = TextSubtext((const char *)String_val(text), (int)Int_val(position), (int)Int_val(length));
    return Val_string(result);
}

value raylib_TextReplace(value text, value replace, value by)
{
    char* result = TextReplace((const char *)String_val(text), (const char *)String_val(replace), (const char *)String_val(by));
    return Val_PtrChar(result);
}

value raylib_TextInsert(value text, value insert, value position)
{
    char* result = TextInsert((const char *)String_val(text), (const char *)String_val(insert), (int)Int_val(position));
    return Val_PtrChar(result);
}

value raylib_TextJoin(value textList, value count, value delimiter)
{
    const char * io0 = String_val(textList);
    const char * result = TextJoin(&io0, (int)Int_val(count), (const char *)String_val(delimiter));
    {
        value res;
        Push_roots(r, 2);
        r[0] = Val_string(result);
        r[1] = Val_string(io0);
        res = alloc_tuple(2);
        Field(res, 0) = r[0];
        Field(res, 1) = r[1];
        Pop_roots();
        return res;
    }
}

value raylib_TextSplit(value text, value delimiter, value count)
{
    int io2 = Int_val(count);
    const char** result = TextSplit((const char *)String_val(text), (char)Int_val(delimiter), &io2);
    {
        value res;
        Push_roots(r, 2);
        r[0] = Val_PtrStr(result);
        r[1] = Val_int(io2);
        res = alloc_tuple(2);
        Field(res, 0) = r[0];
        Field(res, 1) = r[1];
        Pop_roots();
        return res;
    }
}

value raylib_TextAppend(value text, value append, value position)
{
    int io2 = Int_val(position);
    TextAppend(PtrChar_val(text), (const char *)String_val(append), &io2);
    return Val_int(io2);
}

value raylib_TextFindIndex(value text, value find)
{
    int result = TextFindIndex((const char *)String_val(text), (const char *)String_val(find));
    return Val_int(result);
}

value raylib_TextToUpper(value text)
{
    const char * result = TextToUpper((const char *)String_val(text));
    return Val_string(result);
}

value raylib_TextToLower(value text)
{
    const char * result = TextToLower((const char *)String_val(text));
    return Val_string(result);
}

value raylib_TextToPascal(value text)
{
    const char * result = TextToPascal((const char *)String_val(text));
    return Val_string(result);
}

value raylib_TextToSnake(value text)
{
    const char * result = TextToSnake((const char *)String_val(text));
    return Val_string(result);
}

value raylib_TextToCamel(value text)
{
    const char * result = TextToCamel((const char *)String_val(text));
    return Val_string(result);
}

value raylib_TextToInteger(value text)
{
    int result = TextToInteger((const char *)String_val(text));
    return Val_int(result);
}

value raylib_TextToFloat(value text)
{
    float result = TextToFloat((const char *)String_val(text));
    return copy_double(result);
}

value raylib_DrawLine3D(value startPos, value endPos, value color)
{
    DrawLine3D(Vector3_val(startPos), Vector3_val(endPos), Color_of_value(color));
    return Val_unit;
}

value raylib_DrawPoint3D(value position, value color)
{
    DrawPoint3D(Vector3_val(position), Color_of_value(color));
    return Val_unit;
}

value raylib_DrawCircle3D(value center, value radius, value rotationAxis, value rotationAngle, value color)
{
    DrawCircle3D(Vector3_val(center), (float)Double_val(radius), Vector3_val(rotationAxis), (float)Double_val(rotationAngle), Color_of_value(color));
    return Val_unit;
}

value raylib_DrawTriangle3D(value v1, value v2, value v3, value color)
{
    DrawTriangle3D(Vector3_val(v1), Vector3_val(v2), Vector3_val(v3), Color_of_value(color));
    return Val_unit;
}

value raylib_DrawTriangleStrip3D(value points, value pointCount, value color)
{
    mlsize_t n0 = Wosize_val(points);
    Vector3 *arr0 = n0 ? (Vector3 *)malloc(n0 * sizeof(Vector3)) : NULL;
    { mlsize_t k; for (k = 0; k < n0; k++) arr0[k] = Vector3_val(Field(points, k)); }
    DrawTriangleStrip3D(arr0, (int)Int_val(pointCount), Color_of_value(color));
    free(arr0);
    return Val_unit;
}

value raylib_DrawCube(value position, value width, value height, value length, value color)
{
    DrawCube(Vector3_val(position), (float)Double_val(width), (float)Double_val(height), (float)Double_val(length), Color_of_value(color));
    return Val_unit;
}

value raylib_DrawCubeV(value position, value size, value color)
{
    DrawCubeV(Vector3_val(position), Vector3_val(size), Color_of_value(color));
    return Val_unit;
}

value raylib_DrawCubeWires(value position, value width, value height, value length, value color)
{
    DrawCubeWires(Vector3_val(position), (float)Double_val(width), (float)Double_val(height), (float)Double_val(length), Color_of_value(color));
    return Val_unit;
}

value raylib_DrawCubeWiresV(value position, value size, value color)
{
    DrawCubeWiresV(Vector3_val(position), Vector3_val(size), Color_of_value(color));
    return Val_unit;
}

value raylib_DrawSphere(value centerPos, value radius, value color)
{
    DrawSphere(Vector3_val(centerPos), (float)Double_val(radius), Color_of_value(color));
    return Val_unit;
}

value raylib_DrawSphereEx(value centerPos, value radius, value rings, value slices, value color)
{
    DrawSphereEx(Vector3_val(centerPos), (float)Double_val(radius), (int)Int_val(rings), (int)Int_val(slices), Color_of_value(color));
    return Val_unit;
}

value raylib_DrawSphereWires(value centerPos, value radius, value rings, value slices, value color)
{
    DrawSphereWires(Vector3_val(centerPos), (float)Double_val(radius), (int)Int_val(rings), (int)Int_val(slices), Color_of_value(color));
    return Val_unit;
}

value raylib_DrawCylinder(value args)
{
    DrawCylinder(Vector3_val(Field(args, 0)), (float)Double_val(Field(args, 1)), (float)Double_val(Field(args, 2)), (float)Double_val(Field(args, 3)), (int)Int_val(Field(args, 4)), Color_of_value(Field(args, 5)));
    return Val_unit;
}

value raylib_DrawCylinderEx(value args)
{
    DrawCylinderEx(Vector3_val(Field(args, 0)), Vector3_val(Field(args, 1)), (float)Double_val(Field(args, 2)), (float)Double_val(Field(args, 3)), (int)Int_val(Field(args, 4)), Color_of_value(Field(args, 5)));
    return Val_unit;
}

value raylib_DrawCylinderWires(value args)
{
    DrawCylinderWires(Vector3_val(Field(args, 0)), (float)Double_val(Field(args, 1)), (float)Double_val(Field(args, 2)), (float)Double_val(Field(args, 3)), (int)Int_val(Field(args, 4)), Color_of_value(Field(args, 5)));
    return Val_unit;
}

value raylib_DrawCylinderWiresEx(value args)
{
    DrawCylinderWiresEx(Vector3_val(Field(args, 0)), Vector3_val(Field(args, 1)), (float)Double_val(Field(args, 2)), (float)Double_val(Field(args, 3)), (int)Int_val(Field(args, 4)), Color_of_value(Field(args, 5)));
    return Val_unit;
}

value raylib_DrawCapsule(value args)
{
    DrawCapsule(Vector3_val(Field(args, 0)), Vector3_val(Field(args, 1)), (float)Double_val(Field(args, 2)), (int)Int_val(Field(args, 3)), (int)Int_val(Field(args, 4)), Color_of_value(Field(args, 5)));
    return Val_unit;
}

value raylib_DrawCapsuleWires(value args)
{
    DrawCapsuleWires(Vector3_val(Field(args, 0)), Vector3_val(Field(args, 1)), (float)Double_val(Field(args, 2)), (int)Int_val(Field(args, 3)), (int)Int_val(Field(args, 4)), Color_of_value(Field(args, 5)));
    return Val_unit;
}

value raylib_DrawPlane(value centerPos, value size, value color)
{
    DrawPlane(Vector3_val(centerPos), Vector2_val(size), Color_of_value(color));
    return Val_unit;
}

value raylib_DrawRay(value ray, value color)
{
    DrawRay(Ray_val(ray), Color_of_value(color));
    return Val_unit;
}

value raylib_DrawGrid(value slices, value spacing)
{
    DrawGrid((int)Int_val(slices), (float)Double_val(spacing));
    return Val_unit;
}

value raylib_LoadModel(value fileName)
{
    Model result = LoadModel((const char *)String_val(fileName));
    return Val_Model(result);
}

value raylib_LoadModelFromMesh(value mesh)
{
    Model result = LoadModelFromMesh(Mesh_val(mesh));
    return Val_Model(result);
}

value raylib_IsModelValid(value model)
{
    bool result = IsModelValid(Model_val(model));
    return Val_bool(result);
}

value raylib_UnloadModel(value model)
{
    UnloadModel(Model_val(model));
    return Val_unit;
}

value raylib_GetModelBoundingBox(value model)
{
    BoundingBox result = GetModelBoundingBox(Model_val(model));
    return Val_BoundingBox(result);
}

value raylib_DrawModel(value model, value position, value scale, value tint)
{
    DrawModel(Model_val(model), Vector3_val(position), (float)Double_val(scale), Color_of_value(tint));
    return Val_unit;
}

value raylib_DrawModelEx(value args)
{
    DrawModelEx(Model_val(Field(args, 0)), Vector3_val(Field(args, 1)), Vector3_val(Field(args, 2)), (float)Double_val(Field(args, 3)), Vector3_val(Field(args, 4)), Color_of_value(Field(args, 5)));
    return Val_unit;
}

value raylib_DrawModelWires(value model, value position, value scale, value tint)
{
    DrawModelWires(Model_val(model), Vector3_val(position), (float)Double_val(scale), Color_of_value(tint));
    return Val_unit;
}

value raylib_DrawModelWiresEx(value args)
{
    DrawModelWiresEx(Model_val(Field(args, 0)), Vector3_val(Field(args, 1)), Vector3_val(Field(args, 2)), (float)Double_val(Field(args, 3)), Vector3_val(Field(args, 4)), Color_of_value(Field(args, 5)));
    return Val_unit;
}

value raylib_DrawModelPoints(value model, value position, value scale, value tint)
{
    DrawModelPoints(Model_val(model), Vector3_val(position), (float)Double_val(scale), Color_of_value(tint));
    return Val_unit;
}

value raylib_DrawModelPointsEx(value args)
{
    DrawModelPointsEx(Model_val(Field(args, 0)), Vector3_val(Field(args, 1)), Vector3_val(Field(args, 2)), (float)Double_val(Field(args, 3)), Vector3_val(Field(args, 4)), Color_of_value(Field(args, 5)));
    return Val_unit;
}

value raylib_DrawBoundingBox(value box, value color)
{
    DrawBoundingBox(BoundingBox_val(box), Color_of_value(color));
    return Val_unit;
}

value raylib_DrawBillboard(value camera, value texture, value position, value scale, value tint)
{
    DrawBillboard(Camera3D_val(camera), Texture_val(texture), Vector3_val(position), (float)Double_val(scale), Color_of_value(tint));
    return Val_unit;
}

value raylib_DrawBillboardRec(value args)
{
    DrawBillboardRec(Camera3D_val(Field(args, 0)), Texture_val(Field(args, 1)), Rectangle_val(Field(args, 2)), Vector3_val(Field(args, 3)), Vector2_val(Field(args, 4)), Color_of_value(Field(args, 5)));
    return Val_unit;
}

value raylib_DrawBillboardPro(value args)
{
    DrawBillboardPro(Camera3D_val(Field(args, 0)), Texture_val(Field(args, 1)), Rectangle_val(Field(args, 2)), Vector3_val(Field(args, 3)), Vector3_val(Field(args, 4)), Vector2_val(Field(args, 5)), Vector2_val(Field(args, 6)), (float)Double_val(Field(args, 7)), Color_of_value(Field(args, 8)));
    return Val_unit;
}

value raylib_UploadMesh(value mesh, value dynamic)
{
    Mesh io0 = Mesh_val(mesh);
    UploadMesh(&io0, (bool)Bool_val(dynamic));
    return Val_Mesh(io0);
}

value raylib_UpdateMeshBuffer(value mesh, value index, value data, value dataSize, value offset)
{
    UpdateMeshBuffer(Mesh_val(mesh), (int)Int_val(index), PtrVoid_val(data), (int)Int_val(dataSize), (int)Int_val(offset));
    return Val_unit;
}

value raylib_UnloadMesh(value mesh)
{
    UnloadMesh(Mesh_val(mesh));
    return Val_unit;
}

value raylib_DrawMesh(value mesh, value material, value transform)
{
    DrawMesh(Mesh_val(mesh), Material_val(material), Matrix_val(transform));
    return Val_unit;
}

value raylib_DrawMeshInstanced(value mesh, value material, value transforms, value instances)
{
    mlsize_t n2 = Wosize_val(transforms);
    Matrix *arr2 = n2 ? (Matrix *)malloc(n2 * sizeof(Matrix)) : NULL;
    { mlsize_t k; for (k = 0; k < n2; k++) arr2[k] = Matrix_val(Field(transforms, k)); }
    DrawMeshInstanced(Mesh_val(mesh), Material_val(material), arr2, (int)Int_val(instances));
    free(arr2);
    return Val_unit;
}

value raylib_GetMeshBoundingBox(value mesh)
{
    BoundingBox result = GetMeshBoundingBox(Mesh_val(mesh));
    return Val_BoundingBox(result);
}

value raylib_GenMeshTangents(value mesh)
{
    Mesh io0 = Mesh_val(mesh);
    GenMeshTangents(&io0);
    return Val_Mesh(io0);
}

value raylib_ExportMesh(value mesh, value fileName)
{
    bool result = ExportMesh(Mesh_val(mesh), (const char *)String_val(fileName));
    return Val_bool(result);
}

value raylib_ExportMeshAsCode(value mesh, value fileName)
{
    bool result = ExportMeshAsCode(Mesh_val(mesh), (const char *)String_val(fileName));
    return Val_bool(result);
}

value raylib_GenMeshPoly(value sides, value radius)
{
    Mesh result = GenMeshPoly((int)Int_val(sides), (float)Double_val(radius));
    return Val_Mesh(result);
}

value raylib_GenMeshPlane(value width, value length, value resX, value resZ)
{
    Mesh result = GenMeshPlane((float)Double_val(width), (float)Double_val(length), (int)Int_val(resX), (int)Int_val(resZ));
    return Val_Mesh(result);
}

value raylib_GenMeshCube(value width, value height, value length)
{
    Mesh result = GenMeshCube((float)Double_val(width), (float)Double_val(height), (float)Double_val(length));
    return Val_Mesh(result);
}

value raylib_GenMeshSphere(value radius, value rings, value slices)
{
    Mesh result = GenMeshSphere((float)Double_val(radius), (int)Int_val(rings), (int)Int_val(slices));
    return Val_Mesh(result);
}

value raylib_GenMeshHemiSphere(value radius, value rings, value slices)
{
    Mesh result = GenMeshHemiSphere((float)Double_val(radius), (int)Int_val(rings), (int)Int_val(slices));
    return Val_Mesh(result);
}

value raylib_GenMeshCylinder(value radius, value height, value slices)
{
    Mesh result = GenMeshCylinder((float)Double_val(radius), (float)Double_val(height), (int)Int_val(slices));
    return Val_Mesh(result);
}

value raylib_GenMeshCone(value radius, value height, value slices)
{
    Mesh result = GenMeshCone((float)Double_val(radius), (float)Double_val(height), (int)Int_val(slices));
    return Val_Mesh(result);
}

value raylib_GenMeshTorus(value radius, value size, value radSeg, value sides)
{
    Mesh result = GenMeshTorus((float)Double_val(radius), (float)Double_val(size), (int)Int_val(radSeg), (int)Int_val(sides));
    return Val_Mesh(result);
}

value raylib_GenMeshKnot(value radius, value size, value radSeg, value sides)
{
    Mesh result = GenMeshKnot((float)Double_val(radius), (float)Double_val(size), (int)Int_val(radSeg), (int)Int_val(sides));
    return Val_Mesh(result);
}

value raylib_GenMeshHeightmap(value heightmap, value size)
{
    Mesh result = GenMeshHeightmap(Image_val(heightmap), Vector3_val(size));
    return Val_Mesh(result);
}

value raylib_GenMeshCubicmap(value cubicmap, value cubeSize)
{
    Mesh result = GenMeshCubicmap(Image_val(cubicmap), Vector3_val(cubeSize));
    return Val_Mesh(result);
}

value raylib_LoadMaterials(value fileName, value materialCount)
{
    int io1 = Int_val(materialCount);
    Material* result = LoadMaterials((const char *)String_val(fileName), &io1);
    {
        value res;
        Push_roots(r, 2);
        r[0] = Val_PtrMaterial(result);
        r[1] = Val_int(io1);
        res = alloc_tuple(2);
        Field(res, 0) = r[0];
        Field(res, 1) = r[1];
        Pop_roots();
        return res;
    }
}

value raylib_LoadMaterialDefault(value unit)
{
    Material result = LoadMaterialDefault();
    return Val_Material(result);
}

value raylib_IsMaterialValid(value material)
{
    bool result = IsMaterialValid(Material_val(material));
    return Val_bool(result);
}

value raylib_UnloadMaterial(value material)
{
    UnloadMaterial(Material_val(material));
    return Val_unit;
}

value raylib_SetMaterialTexture(value material, value mapType, value texture)
{
    Material io0 = Material_val(material);
    SetMaterialTexture(&io0, (int)Int_val(mapType), Texture_val(texture));
    return Val_Material(io0);
}

value raylib_SetModelMeshMaterial(value model, value meshId, value materialId)
{
    Model io0 = Model_val(model);
    SetModelMeshMaterial(&io0, (int)Int_val(meshId), (int)Int_val(materialId));
    return Val_Model(io0);
}

value raylib_LoadModelAnimations(value fileName, value animCount)
{
    int io1 = Int_val(animCount);
    ModelAnimation* result = LoadModelAnimations((const char *)String_val(fileName), &io1);
    {
        value res;
        Push_roots(r, 2);
        r[0] = Val_PtrModelAnimation(result);
        r[1] = Val_int(io1);
        res = alloc_tuple(2);
        Field(res, 0) = r[0];
        Field(res, 1) = r[1];
        Pop_roots();
        return res;
    }
}

value raylib_UpdateModelAnimation(value model, value anim, value frame)
{
    UpdateModelAnimation(Model_val(model), ModelAnimation_val(anim), (int)Int_val(frame));
    return Val_unit;
}

value raylib_UpdateModelAnimationBones(value model, value anim, value frame)
{
    UpdateModelAnimationBones(Model_val(model), ModelAnimation_val(anim), (int)Int_val(frame));
    return Val_unit;
}

value raylib_UnloadModelAnimation(value anim)
{
    UnloadModelAnimation(ModelAnimation_val(anim));
    return Val_unit;
}

value raylib_UnloadModelAnimations(value animations, value animCount)
{
    UnloadModelAnimations(PtrModelAnimation_val(animations), (int)Int_val(animCount));
    return Val_unit;
}

value raylib_IsModelAnimationValid(value model, value anim)
{
    bool result = IsModelAnimationValid(Model_val(model), ModelAnimation_val(anim));
    return Val_bool(result);
}

value raylib_CheckCollisionSpheres(value center1, value radius1, value center2, value radius2)
{
    bool result = CheckCollisionSpheres(Vector3_val(center1), (float)Double_val(radius1), Vector3_val(center2), (float)Double_val(radius2));
    return Val_bool(result);
}

value raylib_CheckCollisionBoxes(value box1, value box2)
{
    bool result = CheckCollisionBoxes(BoundingBox_val(box1), BoundingBox_val(box2));
    return Val_bool(result);
}

value raylib_CheckCollisionBoxSphere(value box, value center, value radius)
{
    bool result = CheckCollisionBoxSphere(BoundingBox_val(box), Vector3_val(center), (float)Double_val(radius));
    return Val_bool(result);
}

value raylib_GetRayCollisionSphere(value ray, value center, value radius)
{
    RayCollision result = GetRayCollisionSphere(Ray_val(ray), Vector3_val(center), (float)Double_val(radius));
    return Val_RayCollision(result);
}

value raylib_GetRayCollisionBox(value ray, value box)
{
    RayCollision result = GetRayCollisionBox(Ray_val(ray), BoundingBox_val(box));
    return Val_RayCollision(result);
}

value raylib_GetRayCollisionMesh(value ray, value mesh, value transform)
{
    RayCollision result = GetRayCollisionMesh(Ray_val(ray), Mesh_val(mesh), Matrix_val(transform));
    return Val_RayCollision(result);
}

value raylib_GetRayCollisionTriangle(value ray, value p1, value p2, value p3)
{
    RayCollision result = GetRayCollisionTriangle(Ray_val(ray), Vector3_val(p1), Vector3_val(p2), Vector3_val(p3));
    return Val_RayCollision(result);
}

value raylib_GetRayCollisionQuad(value ray, value p1, value p2, value p3, value p4)
{
    RayCollision result = GetRayCollisionQuad(Ray_val(ray), Vector3_val(p1), Vector3_val(p2), Vector3_val(p3), Vector3_val(p4));
    return Val_RayCollision(result);
}

value raylib_InitAudioDevice(value unit)
{
    InitAudioDevice();
    return Val_unit;
}

value raylib_CloseAudioDevice(value unit)
{
    CloseAudioDevice();
    return Val_unit;
}

value raylib_IsAudioDeviceReady(value unit)
{
    bool result = IsAudioDeviceReady();
    return Val_bool(result);
}

value raylib_SetMasterVolume(value volume)
{
    SetMasterVolume((float)Double_val(volume));
    return Val_unit;
}

value raylib_GetMasterVolume(value unit)
{
    float result = GetMasterVolume();
    return copy_double(result);
}

value raylib_LoadWave(value fileName)
{
    Wave result = LoadWave((const char *)String_val(fileName));
    return Val_Wave(result);
}

value raylib_LoadWaveFromMemory(value fileType, value fileData, value dataSize)
{
    mlsize_t n1 = Wosize_val(fileData);
    unsigned char *arr1 = n1 ? (unsigned char *)malloc(n1 * sizeof(unsigned char)) : NULL;
    { mlsize_t k; for (k = 0; k < n1; k++) arr1[k] = (unsigned char)Int_val(Field(fileData, k)); }
    Wave result = LoadWaveFromMemory((const char *)String_val(fileType), arr1, (int)Int_val(dataSize));
    free(arr1);
    return Val_Wave(result);
}

value raylib_IsWaveValid(value wave)
{
    bool result = IsWaveValid(Wave_val(wave));
    return Val_bool(result);
}

value raylib_LoadSound(value fileName)
{
    Sound result = LoadSound((const char *)String_val(fileName));
    return Val_Sound(result);
}

value raylib_LoadSoundFromWave(value wave)
{
    Sound result = LoadSoundFromWave(Wave_val(wave));
    return Val_Sound(result);
}

value raylib_LoadSoundAlias(value source)
{
    Sound result = LoadSoundAlias(Sound_val(source));
    return Val_Sound(result);
}

value raylib_IsSoundValid(value sound)
{
    bool result = IsSoundValid(Sound_val(sound));
    return Val_bool(result);
}

value raylib_UpdateSound(value sound, value data, value sampleCount)
{
    UpdateSound(Sound_val(sound), PtrVoid_val(data), (int)Int_val(sampleCount));
    return Val_unit;
}

value raylib_UnloadWave(value wave)
{
    UnloadWave(Wave_val(wave));
    return Val_unit;
}

value raylib_UnloadSound(value sound)
{
    UnloadSound(Sound_val(sound));
    return Val_unit;
}

value raylib_UnloadSoundAlias(value alias)
{
    UnloadSoundAlias(Sound_val(alias));
    return Val_unit;
}

value raylib_ExportWave(value wave, value fileName)
{
    bool result = ExportWave(Wave_val(wave), (const char *)String_val(fileName));
    return Val_bool(result);
}

value raylib_ExportWaveAsCode(value wave, value fileName)
{
    bool result = ExportWaveAsCode(Wave_val(wave), (const char *)String_val(fileName));
    return Val_bool(result);
}

value raylib_PlaySound(value sound)
{
    PlaySound(Sound_val(sound));
    return Val_unit;
}

value raylib_StopSound(value sound)
{
    StopSound(Sound_val(sound));
    return Val_unit;
}

value raylib_PauseSound(value sound)
{
    PauseSound(Sound_val(sound));
    return Val_unit;
}

value raylib_ResumeSound(value sound)
{
    ResumeSound(Sound_val(sound));
    return Val_unit;
}

value raylib_IsSoundPlaying(value sound)
{
    bool result = IsSoundPlaying(Sound_val(sound));
    return Val_bool(result);
}

value raylib_SetSoundVolume(value sound, value volume)
{
    SetSoundVolume(Sound_val(sound), (float)Double_val(volume));
    return Val_unit;
}

value raylib_SetSoundPitch(value sound, value pitch)
{
    SetSoundPitch(Sound_val(sound), (float)Double_val(pitch));
    return Val_unit;
}

value raylib_SetSoundPan(value sound, value pan)
{
    SetSoundPan(Sound_val(sound), (float)Double_val(pan));
    return Val_unit;
}

value raylib_WaveCopy(value wave)
{
    Wave result = WaveCopy(Wave_val(wave));
    return Val_Wave(result);
}

value raylib_WaveCrop(value wave, value initFrame, value finalFrame)
{
    Wave io0 = Wave_val(wave);
    WaveCrop(&io0, (int)Int_val(initFrame), (int)Int_val(finalFrame));
    return Val_Wave(io0);
}

value raylib_WaveFormat(value wave, value sampleRate, value sampleSize, value channels)
{
    Wave io0 = Wave_val(wave);
    WaveFormat(&io0, (int)Int_val(sampleRate), (int)Int_val(sampleSize), (int)Int_val(channels));
    return Val_Wave(io0);
}

value raylib_LoadWaveSamples(value wave)
{
    float* result = LoadWaveSamples(Wave_val(wave));
    return Val_PtrFloat(result);
}

value raylib_UnloadWaveSamples(value samples)
{
    UnloadWaveSamples(PtrFloat_val(samples));
    return Val_unit;
}

value raylib_LoadMusicStream(value fileName)
{
    Music result = LoadMusicStream((const char *)String_val(fileName));
    return Val_Music(result);
}

value raylib_LoadMusicStreamFromMemory(value fileType, value data, value dataSize)
{
    mlsize_t n1 = Wosize_val(data);
    unsigned char *arr1 = n1 ? (unsigned char *)malloc(n1 * sizeof(unsigned char)) : NULL;
    { mlsize_t k; for (k = 0; k < n1; k++) arr1[k] = (unsigned char)Int_val(Field(data, k)); }
    Music result = LoadMusicStreamFromMemory((const char *)String_val(fileType), arr1, (int)Int_val(dataSize));
    free(arr1);
    return Val_Music(result);
}

value raylib_IsMusicValid(value music)
{
    bool result = IsMusicValid(Music_val(music));
    return Val_bool(result);
}

value raylib_UnloadMusicStream(value music)
{
    UnloadMusicStream(Music_val(music));
    return Val_unit;
}

value raylib_PlayMusicStream(value music)
{
    PlayMusicStream(Music_val(music));
    return Val_unit;
}

value raylib_IsMusicStreamPlaying(value music)
{
    bool result = IsMusicStreamPlaying(Music_val(music));
    return Val_bool(result);
}

value raylib_UpdateMusicStream(value music)
{
    UpdateMusicStream(Music_val(music));
    return Val_unit;
}

value raylib_StopMusicStream(value music)
{
    StopMusicStream(Music_val(music));
    return Val_unit;
}

value raylib_PauseMusicStream(value music)
{
    PauseMusicStream(Music_val(music));
    return Val_unit;
}

value raylib_ResumeMusicStream(value music)
{
    ResumeMusicStream(Music_val(music));
    return Val_unit;
}

value raylib_SeekMusicStream(value music, value position)
{
    SeekMusicStream(Music_val(music), (float)Double_val(position));
    return Val_unit;
}

value raylib_SetMusicVolume(value music, value volume)
{
    SetMusicVolume(Music_val(music), (float)Double_val(volume));
    return Val_unit;
}

value raylib_SetMusicPitch(value music, value pitch)
{
    SetMusicPitch(Music_val(music), (float)Double_val(pitch));
    return Val_unit;
}

value raylib_SetMusicPan(value music, value pan)
{
    SetMusicPan(Music_val(music), (float)Double_val(pan));
    return Val_unit;
}

value raylib_GetMusicTimeLength(value music)
{
    float result = GetMusicTimeLength(Music_val(music));
    return copy_double(result);
}

value raylib_GetMusicTimePlayed(value music)
{
    float result = GetMusicTimePlayed(Music_val(music));
    return copy_double(result);
}

value raylib_LoadAudioStream(value sampleRate, value sampleSize, value channels)
{
    AudioStream result = LoadAudioStream((unsigned int)Int_val(sampleRate), (unsigned int)Int_val(sampleSize), (unsigned int)Int_val(channels));
    return Val_AudioStream(result);
}

value raylib_IsAudioStreamValid(value stream)
{
    bool result = IsAudioStreamValid(AudioStream_val(stream));
    return Val_bool(result);
}

value raylib_UnloadAudioStream(value stream)
{
    UnloadAudioStream(AudioStream_val(stream));
    return Val_unit;
}

value raylib_UpdateAudioStream(value stream, value data, value frameCount)
{
    UpdateAudioStream(AudioStream_val(stream), PtrVoid_val(data), (int)Int_val(frameCount));
    return Val_unit;
}

value raylib_IsAudioStreamProcessed(value stream)
{
    bool result = IsAudioStreamProcessed(AudioStream_val(stream));
    return Val_bool(result);
}

value raylib_PlayAudioStream(value stream)
{
    PlayAudioStream(AudioStream_val(stream));
    return Val_unit;
}

value raylib_PauseAudioStream(value stream)
{
    PauseAudioStream(AudioStream_val(stream));
    return Val_unit;
}

value raylib_ResumeAudioStream(value stream)
{
    ResumeAudioStream(AudioStream_val(stream));
    return Val_unit;
}

value raylib_IsAudioStreamPlaying(value stream)
{
    bool result = IsAudioStreamPlaying(AudioStream_val(stream));
    return Val_bool(result);
}

value raylib_StopAudioStream(value stream)
{
    StopAudioStream(AudioStream_val(stream));
    return Val_unit;
}

value raylib_SetAudioStreamVolume(value stream, value volume)
{
    SetAudioStreamVolume(AudioStream_val(stream), (float)Double_val(volume));
    return Val_unit;
}

value raylib_SetAudioStreamPitch(value stream, value pitch)
{
    SetAudioStreamPitch(AudioStream_val(stream), (float)Double_val(pitch));
    return Val_unit;
}

value raylib_SetAudioStreamPan(value stream, value pan)
{
    SetAudioStreamPan(AudioStream_val(stream), (float)Double_val(pan));
    return Val_unit;
}

value raylib_SetAudioStreamBufferSizeDefault(value size)
{
    SetAudioStreamBufferSizeDefault((int)Int_val(size));
    return Val_unit;
}

/*
value raylib_SetAudioStreamCallback(value stream, value callback)
{
    SetAudioStreamCallback(AudioStream_val(stream), UNKNOWN(callback));
    return Val_unit;
}
*/

/*
value raylib_AttachAudioStreamProcessor(value stream, value processor)
{
    AttachAudioStreamProcessor(AudioStream_val(stream), UNKNOWN(processor));
    return Val_unit;
}
*/

/*
value raylib_DetachAudioStreamProcessor(value stream, value processor)
{
    DetachAudioStreamProcessor(AudioStream_val(stream), UNKNOWN(processor));
    return Val_unit;
}
*/

/*
value raylib_AttachAudioMixedProcessor(value processor)
{
    AttachAudioMixedProcessor(UNKNOWN(processor));
    return Val_unit;
}
*/

/*
value raylib_DetachAudioMixedProcessor(value processor)
{
    DetachAudioMixedProcessor(UNKNOWN(processor));
    return Val_unit;
}
*/

