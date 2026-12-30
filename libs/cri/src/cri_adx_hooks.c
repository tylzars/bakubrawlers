/* CRI middleware callback thunks, 0x0203de40-0x0203dee8 (precede cri_adx_player.c). */
void (*data_02215898)(int, int) = 0;
void (*data_02215894)(int, int) = 0;
void (*data_02215890)(int) = 0;
void (*data_0221589c)(int) = 0;

typedef struct CriObj {
    int pad[0x2d];
    int h;      /* 0xb4 */
    int v;      /* 0xb8 */
    int v96;    /* 0xbc */
} CriObj;

void func_0203de40(CriObj *o, int a)
{
    if (o->h != 0) {
        data_02215898(o->h, a);
    }
}

void func_0203de64(CriObj *o, int v)
{
    if (o->h != 0) {
        data_02215894(o->h, v);
    }
    o->v = v;
    o->v96 = v / 96;
}

void func_0203deac(int a)
{
    data_0221589c(a);
}

void func_0203dec4(CriObj *o)
{
    if (o->h != 0) {
        data_02215890(o->h);
    }
}
