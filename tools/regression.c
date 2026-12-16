#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

typedef struct { double values[64]; unsigned n; } Series;
static double median(Series *s) {
    for(unsigned i=1;i<s->n;i++) {
        double value=s->values[i];
        unsigned j=i;
        while(j && s->values[j-1]>value) {
            s->values[j]=s->values[j-1];
            j--;
        }
        s->values[j]=value;
    }
    return .5*(s->values[s->n/2]+s->values[(s->n-1)/2]);
}
static int read_times(const char *file,double out[4]) {
    Series data[4]={0};
    FILE *f=fopen(file,"rb");
    if(!f) return 0;
    char line[512];
    int ok=fgets(line,sizeof(line),f)!=NULL;
    while(ok && fgets(line,sizeof(line),f)) {
        char mode[16];
        unsigned count,visible;
        double gather,submit,a,b,c,d,e;
        int n=sscanf(line,"%15[^,],%*u,%u,%u,%lf,%lf,%*f,%lf,%*f,%lf,%*f,%lf,%*f,%lf,%*f,%lf",
                       mode,&count,&visible,&gather,&submit,&a,&b,&c,&d,&e);
        if(n!=10 || count!=32768 || !visible) { ok=0; break; }
        unsigned j=!strcmp(mode,"direct")?0:2;
        if((j && strcmp(mode,"indirect")) || data[j].n>=64) { ok=0; break; }
        data[j].values[data[j].n++]=gather+submit;
        data[j+1].values[data[j+1].n++]=a+b+c+d+e;
    }
    if(ferror(f)) ok=0;
    fclose(f);
    for(unsigned i=0;i<4;i++) {
        if(data[i].n<20) return 0;
        out[i]=median(data+i);
        if(!(out[i]>0) || !isfinite(out[i])) return 0;
    }
    return ok;
}
int main(int argc,char **argv) {
    double ref[4],actual[4];
    if(argc!=3 || !read_times(argv[2],actual)) return 2;
    if(GetFileAttributesA(argv[1])==INVALID_FILE_ATTRIBUTES && GetLastError()==ERROR_FILE_NOT_FOUND) {
        if(!CopyFileA(argv[2],argv[1],TRUE)) return 2;
        printf("Created local reference %s\n",argv[1]);
        return 0;
    }
    if(!read_times(argv[1],ref)) return 2;
    const char *names[]={"direct CPU","direct GPU","indirect CPU","indirect GPU"};
    int failed=0;
    for(unsigned i=0;i<4;i++) {
        double ratio=actual[i]/ref[i];
        printf("%s %.3f -> %.3f ms (%+.1f%%)\n",names[i],ref[i],actual[i],(ratio-1)*100);
        if(ratio>1.25) failed=1;
    }
    return failed;
}
