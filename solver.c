/*
 * solver.c — Kociemba Two-Phase Rubik's Cube Solver
 * Wenglor Students Software Challenge 2026
 *
 * Build (Windows):  gcc -O2 -o solver.exe solver.c
 * Build (Linux):    gcc -O2 -o solver solver.c
 * Run:              solver.exe   (reads input.txt, writes solutions.txt)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ================================================================
 * CUBIE REPRESENTATION
 * ================================================================ */

typedef struct {
    unsigned char cp[8];
    unsigned char co[8];
    unsigned char ep[12];
    unsigned char eo[12];
} CubieCube;

static const CubieCube SOLVED_CUBE = {
    {0,1,2,3,4,5,6,7}, {0,0,0,0,0,0,0,0},
    {0,1,2,3,4,5,6,7,8,9,10,11}, {0,0,0,0,0,0,0,0,0,0,0,0}
};

/* ================================================================
 * 6 BASIC MOVES — standard Kociemba co values
 * ================================================================ */

static const CubieCube basic_moves[6] = {
    /* U */ { {3,0,1,2,4,5,6,7},{0,0,0,0,0,0,0,0},{3,0,1,2,4,5,6,7,8,9,10,11},{0,0,0,0,0,0,0,0,0,0,0,0} },
    /* R */ { {4,1,2,0,7,5,6,3},{2,0,0,1,1,0,0,2},{8,1,2,3,11,5,6,7,4,9,10,0},{0,0,0,0,0,0,0,0,0,0,0,0} },
    /* F */ { {1,5,2,3,0,4,6,7},{1,2,0,0,2,1,0,0},{0,9,2,3,4,8,6,7,1,5,10,11},{0,1,0,0,0,1,0,0,1,1,0,0} },
    /* D */ { {0,1,2,3,5,6,7,4},{0,0,0,0,0,0,0,0},{0,1,2,3,6,4,7,5,8,9,10,11},{0,0,0,0,0,0,0,0,0,0,0,0} },
    /* L */ { {0,2,6,3,4,1,5,7},{0,1,2,0,0,2,1,0},{0,1,10,3,4,5,9,7,8,2,6,11},{0,0,0,0,0,0,0,0,0,0,0,0} },
    /* B */ { {0,1,3,7,4,5,2,6},{0,0,1,2,0,0,2,1},{0,1,2,11,4,5,6,10,8,9,3,7},{0,0,0,1,0,0,0,1,0,0,1,1} },
};

static const char *move_names[18] = {
    "U","R","F","D","L","B",
    "U2","R2","F2","D2","L2","B2",
    "U'","R'","F'","D'","L'","B'"
};



static void cube_multiply(const CubieCube *a, const CubieCube *b, CubieCube *r) {
    int i;
    for (i = 0; i < 8; i++) {
        r->cp[i] = a->cp[b->cp[i]];
        r->co[i] = (a->co[b->cp[i]] + b->co[i]) % 3;
    }
    for (i = 0; i < 12; i++) {
        r->ep[i] = a->ep[b->ep[i]];
        r->eo[i] = (a->eo[b->ep[i]] + b->eo[i]) % 2;
    }
}

static CubieCube move_cubes[18];

static void init_move_cubes(void) {
    int i;
    for (i = 0; i < 6; i++) move_cubes[i] = basic_moves[i];
    for (i = 0; i < 6; i++) cube_multiply(&basic_moves[i], &basic_moves[i], &move_cubes[i+6]);
    for (i = 0; i < 6; i++) cube_multiply(&move_cubes[i+6], &basic_moves[i], &move_cubes[i+12]);
}


 // COORDINATES

static int get_eo(const CubieCube *c) {
    int v=0, i; for (i=10;i>=0;i--) v=v*2+c->eo[i]; return v;
}
static int get_co(const CubieCube *c) {
    int v=0, i; for (i=6;i>=0;i--) v=v*3+c->co[i]; return v;
}

static int Cnk[13][5];
static void init_cnk(void) {
    int n,k;
    for(n=0;n<=12;n++) for(k=0;k<=4;k++){
        if(k==0||n==0){Cnk[n][k]=(k==0)?1:0;continue;}
        Cnk[n][k]=Cnk[n-1][k-1]+Cnk[n-1][k];
    }
}

static int get_ud_slice(const CubieCube *c) {
    int v=0,k=4,i;
    for(i=11;i>=0;i--) if(c->ep[i]>=8){v+=Cnk[i][k];k--;}
    return 494-v;
}

static int get_cp(const CubieCube *c) {
    int v=0,i,j;
    for(i=7;i>=1;i--){int s=0;for(j=i-1;j>=0;j--)if(c->cp[j]>c->cp[i])s++;v=(v+s)*i;}
    return v;
}
static int get_edge8(const CubieCube *c) {
    int v=0,i,j;
    for(i=7;i>=1;i--){int s=0;for(j=i-1;j>=0;j--)if(c->ep[j]>c->ep[i])s++;v=(v+s)*i;}
    return v;
}
static int get_ud_slice_perm(const CubieCube *c) {
    int v=0,i,j,p[4];
    for(i=0;i<4;i++)p[i]=c->ep[i+8]-8;
    for(i=3;i>=1;i--){int s=0;for(j=i-1;j>=0;j--)if(p[j]>p[i])s++;v=(v+s)*i;}
    return v;
}

/* SET coords */
static void set_eo(CubieCube *c, int v) {
    int i,par=0; for(i=0;i<11;i++){c->eo[i]=v&1;par^=c->eo[i];v>>=1;} c->eo[11]=par;
}
static void set_co(CubieCube *c, int v) {
    int i,par=0; for(i=0;i<7;i++){c->co[i]=v%3;par+=c->co[i];v/=3;} c->co[7]=(3-par%3)%3;
}
static void set_ud_slice(CubieCube *c, int v) {
    v=494-v; int occ[12]={0},i,k=4;
    for(i=11;i>=0&&k>0;i--) if(v>=Cnk[i][k]){v-=Cnk[i][k];occ[i]=1;k--;}
    int se=8,oe=0;
    for(i=0;i<12;i++){if(occ[i])c->ep[i]=se++;else c->ep[i]=oe++;}
}

static int factorials[9];
static void init_factorials(void){factorials[0]=1;for(int i=1;i<=8;i++)factorials[i]=factorials[i-1]*i;}

static void set_perm(unsigned char *arr, int n, int v) {
    int used[12]={0},i,j;
    for(i=n-1;i>=0;i--){int f=factorials[i];int idx=(i>0)?v/f:0;if(i>0)v%=f;
    int cnt=0;for(j=n-1;j>=0;j--){if(!used[j]){if(cnt==idx){arr[i]=j;used[j]=1;break;}cnt++;}}}
}
static void set_cp(CubieCube *c,int v){set_perm(c->cp,8,v);}
static void set_edge8(CubieCube *c,int v){set_perm(c->ep,8,v);}
static void set_ud_slice_perm(CubieCube *c,int v){unsigned char p[4];set_perm(p,4,v);for(int i=0;i<4;i++)c->ep[i+8]=p[i]+8;}

/* ================================================================
 * MOVE TABLES
 * ================================================================ */

static short eo_move[2048][18];
static short co_move[2187][18];
static short ud_slice_move[495][18];
static unsigned short cp_move[40320][18];
static unsigned short edge8_move[40320][18];
static unsigned short ud_sp_move[24][18];

static void init_move_tables(void) {
    int c,m; CubieCube cube,result;
    fprintf(stderr,"  EO move table...\n");
    for(c=0;c<2048;c++){cube=SOLVED_CUBE;set_eo(&cube,c);for(m=0;m<18;m++){cube_multiply(&cube,&move_cubes[m],&result);eo_move[c][m]=get_eo(&result);}}
    fprintf(stderr,"  CO move table...\n");
    for(c=0;c<2187;c++){cube=SOLVED_CUBE;set_co(&cube,c);for(m=0;m<18;m++){cube_multiply(&cube,&move_cubes[m],&result);co_move[c][m]=get_co(&result);}}
    fprintf(stderr,"  UD-slice move table...\n");
    for(c=0;c<495;c++){cube=SOLVED_CUBE;set_ud_slice(&cube,c);for(m=0;m<18;m++){cube_multiply(&cube,&move_cubes[m],&result);ud_slice_move[c][m]=get_ud_slice(&result);}}
    fprintf(stderr,"  CP move table...\n");
    for(c=0;c<40320;c++){cube=SOLVED_CUBE;set_cp(&cube,c);for(m=0;m<18;m++){cube_multiply(&cube,&move_cubes[m],&result);cp_move[c][m]=get_cp(&result);}}
    fprintf(stderr,"  Edge8 move table...\n");
    for(c=0;c<40320;c++){cube=SOLVED_CUBE;set_edge8(&cube,c);for(m=0;m<18;m++){cube_multiply(&cube,&move_cubes[m],&result);edge8_move[c][m]=get_edge8(&result);}}
    fprintf(stderr,"  UD-slice perm move table...\n");
    for(c=0;c<24;c++){cube=SOLVED_CUBE;set_ud_slice_perm(&cube,c);for(m=0;m<18;m++){cube_multiply(&cube,&move_cubes[m],&result);ud_sp_move[c][m]=get_ud_slice_perm(&result);}}
}

/* ================================================================
 * PRUNING TABLES
 * ================================================================ */

static unsigned char prune1_co_ud[2187*495];
static unsigned char prune1_eo_ud[2048*495];
static unsigned char prune2_cp_sp[40320*24];
static unsigned char prune2_e8_sp[40320*24];

static const int p2_moves[]={0,6,12,3,9,15,7,8,10,11};
#define N_P2_MOVES 10

static void build_prune_p1(unsigned char *table,int size1,int size2,short mt1[][18],short mt2[][18]){
    int total=size1*size2; memset(table,255,total); table[0]=0; int done=1,depth=0;
    while(done<total&&depth<12){for(int idx=0;idx<total;idx++){if(table[idx]!=depth)continue;int c1=idx/size2,c2=idx%size2;for(int m=0;m<18;m++){int ni=mt1[c1][m]*size2+mt2[c2][m];if(table[ni]==255){table[ni]=depth+1;done++;}}}fprintf(stderr,"    depth %d: %d/%d\n",depth,done,total);depth++;}
}
static void build_prune_p2(unsigned char *table,int size1,int size2,unsigned short mt1[][18],unsigned short mt2[][18]){
    int total=size1*size2;memset(table,255,total);table[0]=0;int done=1,depth=0;
    while(done<total&&depth<18){for(int idx=0;idx<total;idx++){if(table[idx]!=depth)continue;int c1=idx/size2,c2=idx%size2;for(int mi=0;mi<N_P2_MOVES;mi++){int m=p2_moves[mi];int ni=mt1[c1][m]*size2+mt2[c2][m];if(table[ni]==255){table[ni]=depth+1;done++;}}}fprintf(stderr,"    depth %d: %d/%d\n",depth,done,total);depth++;}
}
static void init_pruning(void){
    fprintf(stderr,"  Pruning CO x UD-slice...\n"); build_prune_p1(prune1_co_ud,2187,495,co_move,ud_slice_move);
    fprintf(stderr,"  Pruning EO x UD-slice...\n"); build_prune_p1(prune1_eo_ud,2048,495,eo_move,ud_slice_move);
    fprintf(stderr,"  Pruning CP x UD-slice-perm...\n"); build_prune_p2(prune2_cp_sp,40320,24,cp_move,ud_sp_move);
    fprintf(stderr,"  Pruning Edge8 x UD-slice-perm...\n"); build_prune_p2(prune2_e8_sp,40320,24,edge8_move,ud_sp_move);
}

/* ================================================================
 * IDA* SEARCH
 * ================================================================ */

#define MAX_SOL 30
static int sol_moves[MAX_SOL];
static int sol_len;

static int skip_move(int m,int last){
    if(last<0)return 0; int face=m%6,lface=last%6;
    if(face==lface)return 1;
    if((face+lface)%6==3&&face%3==lface%3&&face>lface)return 1;
    return 0;
}

static int p2_found;
static clock_t solve_start;
static int timed_out;
#define TIMEOUT_CLOCKS (CLOCKS_PER_SEC*5)

static void phase2_dfs(int cp,int e8,int sp,int g,int bound,int last,int p1len){
    if(p2_found||timed_out)return;
    int h1=prune2_cp_sp[cp*24+sp],h2=prune2_e8_sp[e8*24+sp],h=(h1>h2)?h1:h2;
    if(g+h>bound)return;
    if(cp==0&&e8==0&&sp==0){sol_len=p1len+g;p2_found=1;return;}
    if((g&0xFFF)==0&&(clock()-solve_start)>TIMEOUT_CLOCKS){timed_out=1;return;}
    for(int mi=0;mi<N_P2_MOVES;mi++){int m=p2_moves[mi];if(skip_move(m,last))continue;
    sol_moves[p1len+g]=m;phase2_dfs(cp_move[cp][m],edge8_move[e8][m],ud_sp_move[sp][m],g+1,bound,m,p1len);if(p2_found||timed_out)return;}
}

static const CubieCube *cur_cube;
static int total_found;

static void try_phase2(int p1len,int max_total){
    if(total_found||timed_out)return;
    CubieCube c2=*cur_cube,tmp;
    for(int i=0;i<p1len;i++){cube_multiply(&c2,&move_cubes[sol_moves[i]],&tmp);c2=tmp;}
    int cp=get_cp(&c2),e8=get_edge8(&c2),sp=get_ud_slice_perm(&c2);
    if(cp==0&&e8==0&&sp==0){sol_len=p1len;total_found=1;return;}
    int last=(p1len>0)?sol_moves[p1len-1]:-1;
    int p2_budget=max_total-p1len; if(p2_budget<0)return;
    int ph1=prune2_cp_sp[cp*24+sp],ph2=prune2_e8_sp[e8*24+sp],p2_start=(ph1>ph2)?ph1:ph2;
    if(p2_start>p2_budget)return;
    int p2_limit=p2_budget; if(p2_limit>12)p2_limit=12;
    p2_found=0;
    for(int b=p2_start;b<=p2_limit;b++){phase2_dfs(cp,e8,sp,0,b,last,p1len);if(p2_found){total_found=1;return;}}
}

static int p1_max_total;
static void phase1_dfs(int eo,int co,int ud,int g,int bound,int last){
    if(total_found||timed_out)return;
    int h1=prune1_co_ud[co*495+ud],h2=prune1_eo_ud[eo*495+ud],h=(h1>h2)?h1:h2;
    if(g+h>bound)return;
    if(eo==0&&co==0&&ud==0){try_phase2(g,p1_max_total);return;}
    if((g&0xFFF)==0&&(clock()-solve_start)>TIMEOUT_CLOCKS){timed_out=1;return;}
    for(int m=0;m<18;m++){if(skip_move(m,last))continue;sol_moves[g]=m;
    phase1_dfs(eo_move[eo][m],co_move[co][m],ud_slice_move[ud][m],g+1,bound,m);if(total_found||timed_out)return;}
}

static int solve(const CubieCube *cube){
    int eo=get_eo(cube),co=get_co(cube),ud=get_ud_slice(cube);
    int cp=get_cp(cube),e8=get_edge8(cube),sp=get_ud_slice_perm(cube);
    if(eo==0&&co==0&&ud==0&&cp==0&&e8==0&&sp==0){sol_len=0;return 1;}
    cur_cube=cube;total_found=0;timed_out=0;p1_max_total=MAX_SOL;solve_start=clock();
    int h1=prune1_co_ud[co*495+ud],h2=prune1_eo_ud[eo*495+ud],start_bound=(h1>h2)?h1:h2;
    for(int bound=start_bound;bound<=25&&!total_found&&!timed_out;bound++)
        phase1_dfs(eo,co,ud,0,bound,-1);
    return total_found;
}

/* ================================================================
 * INPUT PARSING
 * ================================================================
 * Input: U(9) [L3 F3 R3 B3]x3 D(9) — interleaved, B NOT mirrored
 * std54: U(0-8) R(9-17) F(18-26) D(27-35) L(36-44) B(45-53)
 */

static void parse_line(const char *line, char *std54) {
    memcpy(std54, line, 9);         /* U */
    memcpy(std54+27, line+45, 9);   /* D */
    for (int row = 0; row < 3; row++) {
        const char *r = line + 9 + row * 12;
        std54[36+row*3+0]=r[0]; std54[36+row*3+1]=r[1]; std54[36+row*3+2]=r[2]; /* L */
        std54[18+row*3+0]=r[3]; std54[18+row*3+1]=r[4]; std54[18+row*3+2]=r[5]; /* F */
        std54[9 +row*3+0]=r[6]; std54[9 +row*3+1]=r[7]; std54[9 +row*3+2]=r[8]; /* R */
        std54[45+row*3+0]=r[9]; std54[45+row*3+1]=r[10];std54[45+row*3+2]=r[11];/* B — normal, NOT mirrored */
    }
}

/* Facelet tables — clockwise order (U/D, R/F/L/B cw, F/R/L/B cw) */
static const int cflet[8][3] = {
    {8,  9,  20},  /* URF: U8, R0, F2 */
    {6,  18, 38},  /* UFL: U6, F0, L2 */
    {0,  36, 47},  /* ULB: U0, L0, B2 */
    {2,  45, 11},  /* UBR: U2, B0, R2 */
    {29, 26, 15},  /* DFR: D2, F8, R6 */
    {27, 44, 24},  /* DLF: D0, L8, F6 */
    {33, 53, 42},  /* DBL: D6, B8, L6 */
    {35, 17, 51},  /* DRB: D8, R8, B6 */
};
static const int eflet[12][2] = {
    {5,  10},  /* UR: U5, R1 */
    {7,  19},  /* UF: U7, F1 */
    {3,  37},  /* UL: U3, L1 */
    {1,  46},  /* UB: U1, B1 */
    {32, 16},  /* DR: D5, R7 */
    {28, 25},  /* DF: D1, F7 */
    {30, 43},  /* DL: D3, L7 */
    {34, 52},  /* DB: D7, B7 */
    {23, 12},  /* FR: F5, R3 */
    {21, 41},  /* FL: F3, L5 */
    {50, 39},  /* BL: B5, L3 */
    {48, 14},  /* BR: B3, R5 */
};

static int to_cubie(const char *std54, CubieCube *c) {
    int fc[54], i, j;

    /* Dynamic color->face mapping from centers */
    int center_map[256];
    for (i = 0; i < 256; i++) center_map[i] = -1;
    center_map[(unsigned char)std54[4]]  = 0; /* U center -> face 0 */
    center_map[(unsigned char)std54[13]] = 1; /* R center -> face 1 */
    center_map[(unsigned char)std54[22]] = 2; /* F center -> face 2 */
    center_map[(unsigned char)std54[31]] = 3; /* D center -> face 3 */
    center_map[(unsigned char)std54[40]] = 4; /* L center -> face 4 */
    center_map[(unsigned char)std54[49]] = 5; /* B center -> face 5 */

    for (i = 0; i < 54; i++) {
        fc[i] = center_map[(unsigned char)std54[i]];
        if (fc[i] < 0) return -1;
    }

    /* Corners */
    for (i = 0; i < 8; i++) {
        int f0=fc[cflet[i][0]], f1=fc[cflet[i][1]], f2=fc[cflet[i][2]];
        int found = 0;
        for (j = 0; j < 8; j++) {
            int s0=cflet[j][0]/9, s1=cflet[j][1]/9, s2=cflet[j][2]/9;
            if (f0==s0&&f1==s1&&f2==s2) { c->cp[i]=j; c->co[i]=0; found=1; break; }
            if (f1==s0&&f2==s1&&f0==s2) { c->cp[i]=j; c->co[i]=1; found=1; break; }
            if (f2==s0&&f0==s1&&f1==s2) { c->cp[i]=j; c->co[i]=2; found=1; break; }
        }
        if (!found) return -2;
    }

    /* Edges */
    for (i = 0; i < 12; i++) {
        int f0=fc[eflet[i][0]], f1=fc[eflet[i][1]];
        int found = 0;
        for (j = 0; j < 12; j++) {
            int s0=eflet[j][0]/9, s1=eflet[j][1]/9;
            if (f0==s0&&f1==s1) { c->ep[i]=j; c->eo[i]=0; found=1; break; }
            if (f0==s1&&f1==s0) { c->ep[i]=j; c->eo[i]=1; found=1; break; }
        }
        if (!found) return -3;
    }
    return 0;
}

/* ================================================================
 * MAIN
 * ================================================================ */

int main(void) {
    clock_t t0 = clock();
    init_cnk(); init_factorials(); init_move_cubes();
    fprintf(stderr, "Building move tables...\n"); init_move_tables();
    fprintf(stderr, "Building pruning tables...\n"); init_pruning();
    fprintf(stderr, "Init done in %.1fs\n", (double)(clock()-t0)/CLOCKS_PER_SEC);

    FILE *fin = fopen("input.txt","r");
    if (!fin) { fprintf(stderr,"Cannot open input.txt\n"); return 1; }
    FILE *fout = fopen("solutions.txt","wb");
    if (!fout) { fclose(fin); return 1; }

    char line[256];
    int num=0, ok=0;
    long total_m=0;

    while (fgets(line, sizeof(line), fin)) {
        int len = strlen(line);
        while (len > 0 && (line[len-1]=='\n'||line[len-1]=='\r')) line[--len]=0;
        if (len == 0) continue;  /* skip empty lines entirely */
        if (len != 54) { fprintf(fout,"\n"); num++; continue; }

        char std54[54];
        parse_line(line, std54);

        CubieCube cube;
        if (to_cubie(std54, &cube)) {
            fprintf(stderr, "Cube %d: parse error\n", num+1);
            fprintf(fout,"\n"); num++; continue;
        }

        if (solve(&cube)) {
            for (int i = 0; i < sol_len; i++) {
                if (i) fputc(' ', fout);
                fputs(move_names[sol_moves[i]], fout);
            }
            fputc('\n', fout);
            ok++; total_m += sol_len;
        } else {
            fprintf(fout,"\n");
        }

        num++;
        if (num % 100 == 0)
            fprintf(stderr, "%d/%d solved, avg %.1f moves\n", ok, num, ok?(double)total_m/ok:0);
    }

    fclose(fin); fclose(fout);
    fprintf(stderr, "Done: %d/%d, avg %.1f moves, %.1fs\n",
            ok, num, ok?(double)total_m/ok:0, (double)(clock()-t0)/CLOCKS_PER_SEC);
    return 0;
}
