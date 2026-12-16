#include "timeline.h"
#include <stdio.h>

bool timeline_write(const char *path,const JobTrace *t) {
    if(!t || !t->count || !t->frequency) return false;
    FILE *f=fopen(path,"wb");
    if(!f) return false;
    fputs("<!doctype html><meta charset=utf-8><title>S3DE worker timeline</title>"
          "<style>body{background:#101820;color:#dfebf2;font:15px system-ui;margin:32px}"
          "section{overflow:auto}canvas{display:block}input{width:280px}b{color:#5addbf}"
          "em{color:#ffc266;font-style:normal}output{display:block;margin:14px 0}</style>"
          "<h1>S3DE / Worker timeline</h1><p><b>Own queue</b> &nbsp; <em>Stolen work</em></p>"
          "<label>Zoom <input id=zoom type=range min=0 max=7 value=0></label>"
          "<output id=detail>Hover over a task to inspect its duration.</output>"
          "<section><canvas id=plot></canvas></section><script>const jobs=[",f);
    double us=1000000.0/t->frequency;
    for(unsigned i=0;i<t->count;i++) {
        const JobSpan *j=t->spans+i;
        fprintf(f,"[%.3f,%.3f,%u,%u,%u,%u],\n",j->start*us,j->end*us,
                j->lane,j->queue,j->dispatch,j->index);
    }
    fprintf(f,"];document.body.insertAdjacentHTML('beforeend','<p>%u tasks / %u dropped</p>');",
            t->count,t->dropped);
    fputs("const ctx=plot.getContext('2d');let end=1,lanes=0,scale;"
          "for(const [a,b,l] of jobs){end=Math.max(end,b);lanes=Math.max(lanes,l+1)}"
          "function draw(){plot.width=Math.min(30000,(innerWidth-86)*2**zoom.value);"
          "plot.height=40+lanes*46;scale=(plot.width-70)/end;ctx.font='13px monospace';"
          "ctx.fillStyle='#b9ccdb';for(let i=0;i<lanes;i++)ctx.fillText('W'+i,8,56+i*46);"
          "for(let x=50;x<plot.width;x+=120){ctx.fillStyle='#263a49';ctx.fillRect(x,26,1,plot.height);"
          "ctx.fillStyle='#b9ccdb';ctx.fillText(((x-50)/scale/1000).toFixed(3)+' ms',x,18)}"
          "for(const [a,b,l,q] of jobs){ctx.fillStyle=l==q?'#5addbf':'#ffc266';"
          "ctx.fillRect(50+a*scale,35+l*46,Math.max(1,(b-a)*scale),32)}}"
          "zoom.oninput=draw;window.onresize=draw;draw();"
          "plot.onmousemove=e=>{let t=(e.offsetX-50)/scale,l=Math.floor((e.offsetY-35)/46);"
          "let j=jobs.find(([a,b,i])=>i==l&&a<=t&&t<=Math.max(b,a+1/scale));"
          "detail.textContent=j?'Worker '+l+' / queue '+j[3]+' / dispatch '+j[4]+' / job '+j[5]+"
          "' / '+(j[1]-j[0]).toFixed(2)+' us':'Idle'};</script>",f);
    bool ok=!ferror(f);
    return fclose(f)==0 && ok;
}
