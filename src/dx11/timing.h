#pragma once
typedef struct {
    ID3D11Query *frequency,*stamp[PASS_COUNT+1];
    Timeline sample;
    bool pending;
} Sample;
typedef struct {
    Sample ring[4],*active;
    Timeline last;
    uint64_t frame;
    double start;
    bool ready;
} Timer;
void timer_init(Renderer *);
void timer_begin(Renderer *);
void timer_mark(Renderer *,unsigned pass);
void timer_destroy(Timer *);
