#include <QApplication>
#include <QSettings>
#include <QInputDialog>
#include <QLineEdit>
#include <QMessageBox>
#include <QDateTime>
#include "alphamenu.h"
#include "audio_log.h"
#include <cmath>
#include <QSystemScreenSaver>
#include <QSystemDeviceInfo>
#include <QEvent>
#include <QWidget>
#include <QLabel>
#include <QPainter>
#include <QTimer>
#include <QImage>
#include <QRect>
#include <QMouseEvent>
#include <QResizeEvent>
#include <QGLWidget>
#include <QGLShaderProgram>
#include <QAccelerometer>
#include "engine.h"
#include "offline_rects.h"
#include "gameaudio.h"
#include "benchmarkclock.h"
#ifdef Q_OS_SYMBIAN
#include <coemain.h>
#include <w32std.h>
#include <QSymbianEvent>
#endif
QTM_USE_NAMESPACE

// Observe raw focus notifications without consuming them or changing Qt dispatch.
static int wsFocusEvent=-1;
static unsigned wsFocusSerial=0;
class DoodleApplication : public QApplication {
public:
    DoodleApplication(int &argc,char **argv):QApplication(argc,argv){}
#ifdef Q_OS_SYMBIAN
    bool symbianEventFilter(const QSymbianEvent *event){
      if(event&&event->type()==QSymbianEvent::WindowServerEvent){const TWsEvent *ws=event->windowServerEvent();if(ws){
        if(ws->Type()==EEventFocusLost||ws->Type()==EEventFocusGained){wsFocusEvent=ws->Type()==EEventFocusGained?1:0;++wsFocusSerial;audioLog(QString("WS focus event: %1").arg(wsFocusEvent));}
      }}
      return QApplication::symbianEventFilter(event);
    }
#endif
};

class Probe : public QGLWidget {
    Q_OBJECT
    Engine sim; GameAudio audio; AlphaMenu *resultMenu; GLuint resultTex; bool resultScreen,resultDirty,resultValid; qint64 deathPausedAt; double deathX,deathY0; bool deathLeft; int frameInterval, audioLimit; QElapsedTimer sensorClock; unsigned sensorEvents, touchPresses; double measuredHz; QString bgPath; bool soundEnabled; bool deathNotified; qint64 deathStart; BenchmarkClock clock; QTimer ticker; QAccelerometer sensor; QGLShaderProgram *sprites; GLuint tex[5]; bool spriteOK, sensorOn, interp; int gain, frames; qint64 last,report,prevPaint,sum,maxGap,drawSum,swapSum,idleSum,lastEnd; int slowFrames; bool clearOnly;
    GLuint atlas, nativeBg; int nativeW, nativeH; bool useNativeBg, nativeOK; QRect atlasRects[97]; int atlasW,atlasH,posLoc,uvLoc,imageLoc,opacityLoc; float vertexOpacity;
    QString assetError; bool atlasOK,capture,frozen; qint64 warmUntil; int renderMode,loadCount;
    float uvCache[97][4]; GLfloat verts[300*6*5]; int vertexCount;
    void buildAtlas(){
      QImage packed;
#ifndef DOODLE_RUNTIME_ATLAS
      packed=QImage(":/offline/atlas.png").convertToFormat(QImage::Format_ARGB32);
      atlasW=offlineWidth;atlasH=offlineHeight;
      if(packed.size()!=QSize(atlasW,atlasH)){assetError="Offline atlas missing or wrong size; rerun importer";return;}
      for(int i=1;i<97;++i)atlasRects[i]=QRect(offlineRects[i][0],offlineRects[i][1],offlineRects[i][2],offlineRects[i][3]);
#else
      const char *names[]={"",":/assets/player.png",":/assets/player_short.png",":/assets/platform.png",":/assets/blue.png",":/assets/brown.png",":/assets/break1.png",":/assets/break2.png",":/assets/break3.png",":/assets/digit0.png",":/assets/digit1.png",":/assets/digit2.png",":/assets/digit3.png",":/assets/digit4.png",":/assets/digit5.png",":/assets/digit6.png",":/assets/digit7.png",":/assets/digit8.png",":/assets/digit9.png",":/assets/over.png",":/assets/white.png",":/assets/vertical.png",":/assets/red0.png",":/assets/red1.png",":/assets/red2.png",":/assets/red3.png",":/assets/red4.png",":/assets/red5.png",":/assets/red6.png",":/assets/red7.png",":/assets/spring.png",":/assets/spring_open.png",":/assets/tramp1.png",":/assets/tramp2.png",":/assets/tramp3.png",":/assets/pause.png",":/assets/sprite40.png",":/assets/sprite47.png",":/assets/sprite46.png",":/assets/sprite874.png",":/assets/sprite873.png",":/assets/sprite41.png",":/assets/sprite858.png",":/assets/sprite859.png",":/assets/sprite860.png",":/assets/sprite861.png",":/assets/sprite862.png",":/assets/sprite863.png",":/assets/sprite864.png",":/assets/sprite866.png",":/assets/sprite867.png",":/assets/sprite868.png",":/assets/sprite869.png",":/assets/sprite870.png",":/assets/sprite871.png",":/assets/sprite875.png",":/assets/sprite876.png",":/assets/sprite877.png",":/assets/sprite878.png",":/assets/sprite879.png",":/assets/sprite880.png",":/assets/sprite881.png",":/assets/sprite882.png",":/assets/sprite883.png",":/assets/sprite775.png",":/assets/sprite776.png",":/assets/sprite777.png",":/assets/sprite778.png",":/assets/sprite779.png",":/assets/sprite780.png",":/assets/sprite830.png",":/assets/sprite831.png",":/assets/sprite832.png",":/assets/sprite833.png",":/assets/sprite834.png",":/assets/sprite835.png",":/assets/sprite836.png",":/assets/sprite837.png",":/assets/sprite838.png",":/assets/sprite839.png",":/assets/sprite840.png",":/assets/sprite841.png",":/assets/sprite842.png",":/assets/sprite843.png",":/assets/sprite844.png",":/assets/sprite845.png",":/assets/sprite846.png",":/assets/sprite847.png",":/assets/sprite848.png",":/assets/sprite849.png",":/assets/sprite850.png",":/assets/sprite851.png",":/assets/sprite853.png",":/assets/sprite854.png",":/assets/sprite855.png",":/assets/sprite856.png",":/menu/hud.png"};
      QImage images[97]; int top=2,left=2,rowH=0;atlasW=1024;
      for(int i=1;i<97;++i){images[i]=QImage(names[i]).convertToFormat(QImage::Format_ARGB32);if(images[i].isNull()){assetError=QString("Missing resource: %1").arg(names[i]);return;}if(images[i].width()+4>atlasW){assetError=QString("Sprite too wide: %1").arg(names[i]);return;}int w=images[i].width(),h=images[i].height();if(left+w+2>atlasW){left=2;top+=rowH;rowH=0;}atlasRects[i]=QRect(left,top,w,h);left+=w+4;rowH=qMax(rowH,h+4);}
      atlasH=1;while(atlasH<top+rowH)atlasH*=2;
      packed=QImage(atlasW,atlasH,QImage::Format_ARGB32);if(packed.isNull()){assetError="Atlas CPU allocation failed";return;}packed.fill(0);
      for(int i=1;i<97;++i){const QImage &im=images[i];const QRect &r=atlasRects[i];for(int y=-2;y<im.height()+2;++y)for(int x=-2;x<im.width()+2;++x)packed.setPixel(r.x()+x,r.y()+y,im.pixel(qBound(0,x,im.width()-1),qBound(0,y,im.height()-1)));}
#endif
      GLint limit=0;glGetIntegerv(GL_MAX_TEXTURE_SIZE,&limit);if(atlasW>limit||atlasH>limit){assetError="Atlas exceeds GL limit";return;}
      for(int i=1;i<97;++i){const QRect &r=atlasRects[i];uvCache[i][0]=float(r.x())/atlasW;uvCache[i][1]=float(r.x()+r.width())/atlasW;uvCache[i][2]=1.f-float(r.y())/atlasH;uvCache[i][3]=1.f-float(r.y()+r.height())/atlasH;}
      QImage rgba=QGLWidget::convertToGLFormat(packed);if(rgba.isNull()){assetError="Atlas RGBA conversion failed";return;}GLenum prior=glGetError();if(prior!=GL_NO_ERROR){assetError=QString("GL error before atlas upload: 0x%1").arg(uint(prior),0,16);return;}glGenTextures(1,&atlas);glBindTexture(GL_TEXTURE_2D,atlas);
      glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
      glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
      glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,rgba.width(),rgba.height(),0,GL_RGBA,GL_UNSIGNED_BYTE,rgba.bits());GLenum err=glGetError();atlasOK=atlas!=0&&err==GL_NO_ERROR;if(!atlasOK)assetError=QString("Atlas %1x%2 upload failed: GL 0x%3 (limit %4)").arg(atlasW).arg(atlasH).arg(uint(err),0,16).arg(limit);
    }
    void vertex(float x,float y,float u,float v){int k=vertexCount++*5;verts[k]=x;verts[k+1]=y;verts[k+2]=u;verts[k+3]=v;verts[k+4]=vertexOpacity;}
    void append(int id,float x,float y,float w,float h,bool flip=false,float angle=0,float opacity=1){
      vertexOpacity=opacity;
      if(vertexCount+6>300*6)return;float l=uvCache[id][0],rr=uvCache[id][1],t=uvCache[id][2],b=uvCache[id][3];if(flip)qSwap(l,rr);
      float a=2*x/width()-1,c=2*(x+w)/width()-1,yt=1-2*y/height(),yb=1-2*(y+h)/height();
      if(angle==0){vertex(a,yt,l,t);vertex(c,yt,rr,t);vertex(a,yb,l,b);vertex(a,yb,l,b);vertex(c,yt,rr,t);vertex(c,yb,rr,b);}else{float cs=cos(angle),sn=sin(angle);float cx=x+w/2,cy=y+h/2;float xx[]={-w/2,w/2,-w/2,-w/2,w/2,w/2},yy[]={-h/2,-h/2,h/2,h/2,-h/2,h/2},uu[]={l,rr,l,l,rr,rr},vv[]={t,t,b,b,t,b};for(int i=0;i<6;++i)vertex(2*(cx+xx[i]*cs-yy[i]*sn)/width()-1,1-2*(cy+xx[i]*sn+yy[i]*cs)/height(),uu[i],vv[i]);}
    }
    void foreground(int id,float x,float y,float w,float h,bool flip=false){if(renderMode==0)quad(id,x,y,w,h,flip);else append(id,x,y,w,h,flip);}
    void flushAtlas(){if(!vertexCount)return;glBindTexture(GL_TEXTURE_2D,atlas);sprites->setAttributeArray(posLoc,verts,2,5*sizeof(GLfloat));sprites->setAttributeArray(uvLoc,verts+2,2,5*sizeof(GLfloat));sprites->enableAttributeArray(opacityLoc);sprites->setAttributeArray(opacityLoc,verts+4,1,5*sizeof(GLfloat));glDrawArrays(GL_TRIANGLES,0,vertexCount);sprites->disableAttributeArray(opacityLoc);}
    const char *modeName()const{return clearOnly?"CLEAR":!spriteOK?"FAIL":renderMode==0?"LEGACY":!atlasOK&&renderMode!=2?"ATLAS FAIL":renderMode==1?"BATCH":renderMode==2?"BG":"FG";}

    void loadSprites(){
      sprites=new QGLShaderProgram(this); spriteOK=sprites->addShaderFromSourceCode(QGLShader::Vertex,"attribute vec2 pos; attribute vec2 uv; attribute float opacity; varying vec2 t; varying float a; void main(){gl_Position=vec4(pos,0.,1.);t=uv;a=opacity;}")&&sprites->addShaderFromSourceCode(QGLShader::Fragment,"#ifdef GL_ES\nprecision mediump float;\n#endif\nvarying vec2 t; varying float a; uniform sampler2D image; void main(){vec4 c=texture2D(image,t);gl_FragColor=vec4(c.rgb,c.a*a);}")&&sprites->link();
      if(!spriteOK){assetError="Sprite shader failed: "+sprites->log();return;} const char* names[]={":/assets/background.png",":/assets/player.png",":/assets/player_short.png",":/assets/platform.png",":/menu/loading.png"}; glGenTextures(5,tex);
      for(int i=0;i<5;++i){QImage im(names[i]); if(im.isNull()){spriteOK=false;assetError=QString("Missing base resource: %1").arg(names[i]);return;} if(i==4){loadingTextW=im.width();loadingTextH=im.height();} QImage rgba=QGLWidget::convertToGLFormat(im); glBindTexture(GL_TEXTURE_2D,tex[i]); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,rgba.width(),rgba.height(),0,GL_RGBA,GL_UNSIGNED_BYTE,rgba.bits());}
      posLoc=sprites->attributeLocation("pos");uvLoc=sprites->attributeLocation("uv");imageLoc=sprites->uniformLocation("image");opacityLoc=sprites->attributeLocation("opacity");
    }
    void prepareNativeBackground(){
      if(!useNativeBg || width()<=0 || height()<=0)return;
      if(nativeW==width() && nativeH==height())return;
      nativeW=width();nativeH=height();nativeOK=false;
      QImage opaque(QCoreApplication::applicationDirPath()+"/doodle_assets/offline_background.png");
      if(opaque.isNull())opaque.load(":/offline/background.png");
      if(opaque.size()==QSize(nativeW,nativeH)){opaque=opaque.convertToFormat(QImage::Format_RGB32);bgPath="offline";}
      else {QImage original(":/assets/background.png");if(original.isNull())return;
      opaque=QImage(nativeW,nativeH,QImage::Format_RGB32);if(opaque.isNull())return;
      opaque.fill(qRgb(247,242,220));
      {QPainter p(&opaque);p.setRenderHint(QPainter::SmoothPixmapTransform,true);p.drawImage(opaque.rect(),original);}bgPath="runtime";}
      QImage rgba=QGLWidget::convertToGLFormat(opaque);if(rgba.isNull())return;
      if(!nativeBg)glGenTextures(1,&nativeBg);glBindTexture(GL_TEXTURE_2D,nativeBg);
      glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
      glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
      glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,rgba.width(),rgba.height(),0,GL_RGBA,GL_UNSIGNED_BYTE,rgba.bits());nativeOK=nativeBg!=0&&glGetError()==GL_NO_ERROR;
    }
    void quad(int id,float x,float y,float w,float h,bool flip=false){float a=2*x/width()-1,b=1-2*y/height(),c=2*(x+w)/width()-1,d=1-2*(y+h)/height(); GLfloat pos[]={a,b,c,b,a,d,c,d};float l=flip?1:0,r=flip?0:1;GLfloat uv[]={l,1,r,1,l,0,r,0};glBindTexture(GL_TEXTURE_2D,id==0&&useNativeBg&&nativeOK?nativeBg:tex[id]);if(id==0){sprites->setAttributeArray(posLoc,pos,2);sprites->setAttributeArray(uvLoc,uv,2);}else{sprites->setAttributeArray("pos",pos,2);sprites->setAttributeArray("uv",uv,2);}glDrawArrays(GL_TRIANGLE_STRIP,0,4);}
    void objectSprite(int id,float x,float y,float scale,bool flip=false,bool bottom=false,float opacity=1){float w=atlasRects[id].width()/1.5f*scale,h=atlasRects[id].height()/1.5f*scale;append(id,x-w/2,y-(bottom?h:h/2),w,h,flip,0,opacity);}
    void drawObjects(bool background,double alpha,double cam,float scale){for(int i=0;i<sim.enemyCount;++i){const Engine::Enemy &a=sim.enemies[i];if(a.id==32||(a.id==4)!=background)continue;float x=(a.oldX+(a.x-a.oldX)*alpha)/2048.f*scale,y=height()-(a.oldY+(a.y-a.oldY)*alpha-cam)/2048.f*scale;if(y< -150||y>height()+150)continue;int id=0;switch(a.id){case 4:id=36;break;case 7:id=39;break;case 8:id=40;break;case 9:id=41;break;case 11:id=47;break;case 5:objectSprite(37,x,y-68/1.5f*scale,scale);if((sim.ticks/6+i)%3!=1)objectSprite(38,x,y+24/1.5f*scale,scale);continue;
case 10:{unsigned f=(sim.ticks*11/32)%9;id=42+(f<=4?f:8-f);break;}
case 30:id=49+(sim.ticks*11/64)%6;break;
case 31:id=47+(a.age/64)%2;break;
case 22:id=55+(sim.ticks*11/32)%4;break;
case 26:id=a.flash>0?62:61;break;}
if(id)objectSprite(id,x,y,scale,a.id==9&&a.dx<0,a.id==26);if(a.id==22&&a.flash>0)objectSprite(60,x,y,scale);}}
    // Results artwork is rasterized once, then composited by the same GL renderer.
    void drawResultOverlay(float opacity,float offset=0.f){
      if(!resultMenu)return;
      if(resultDirty){resultDirty=false;resultValid=false;QImage im=resultMenu->resultImage(qint64(sim.score()));if(im.isNull())return;QImage rgba=QGLWidget::convertToGLFormat(im);if(rgba.isNull())return;
        if(!resultTex)glGenTextures(1,&resultTex);glBindTexture(GL_TEXTURE_2D,resultTex);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,rgba.width(),rgba.height(),0,GL_RGBA,GL_UNSIGNED_BYTE,rgba.bits());const GLenum err=glGetError();resultValid=resultTex!=0&&err==GL_NO_ERROR;if(!resultValid)audioLog(QString("Results texture upload failed: GL 0x%1").arg(uint(err),0,16));}
      if(!resultValid)return;
      const float shift=2.f*offset/qMax(1,height());
      const GLfloat pos[]={-1,1-shift,1,1-shift,-1,-1-shift,1,-1-shift},uv[]={0,1,1,1,0,0,1,0};
      glBindTexture(GL_TEXTURE_2D,resultTex);sprites->disableAttributeArray(opacityLoc);sprites->setAttributeValue(opacityLoc,opacity);sprites->setAttributeArray(posLoc,pos,2);sprites->setAttributeArray(uvLoc,uv,2);glDrawArrays(GL_TRIANGLE_STRIP,0,4);sprites->setAttributeValue(opacityLoc,1.f);
    }
    void paintResult(){if(spriteOK&&sprites->bind()){glActiveTexture(GL_TEXTURE0);sprites->disableAttributeArray(opacityLoc);sprites->setAttributeValue(opacityLoc,1.f);sprites->setUniformValue(imageLoc,0);sprites->enableAttributeArray(posLoc);sprites->enableAttributeArray(uvLoc);glDisable(GL_BLEND);quad(0,0,0,width(),height());glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);drawResultOverlay(1.f);sprites->disableAttributeArray(posLoc);sprites->disableAttributeArray(uvLoc);sprites->release();glDisable(GL_BLEND);}swapBuffers();}
    void gamePaint(){
      qint64 now=clock.nowNs();const double frameSeconds=qBound(0.0,(now-last)/1000000000.0,0.1);int raw=0;if(sensorOn&&sensor.reading())raw=qBound(-65535,int(-sensor.reading()->x()/9.80665*65535*gain/100.0),65535);sim.advance(now-last,raw);last=now;if(soundEnabled)for(int i=0;i<sim.audioCount;++i)audio.event(sim.audioQueue[i]);sim.audioCount=0;
      // Presentation only: the simulation and final score are already frozen.
      const bool fall=sim.dead&&!sim.captureType;
      if(fall&&deathStart<0){deathStart=now;endSensorMeasure();deathX=sim.x/2048.0;deathY0=height()*320.0/qMax(1,width())-(sim.y-sim.camera)/2048.0;deathLeft=sim.left;resultDirty=true;if(resultMenu)resultMenu->beginResult();}
      const double seconds=fall?qMax(0.0,(now-deathStart)/1000000000.0):0.0;
      const double view=fall?height()*320.0/qMax(1,width()):0.0;
      // Three stacked sections: old scene, one empty viewport, then results.
      const double travel=2.0*view;
      const double scroll=fall?qMin(travel,1200.0*seconds):0.0;
      const double holdY=view*0.68;
      const double fallY=fall?qMax(holdY,deathY0-660.0*qMin(seconds,travel/1200.0))+540.0*qMax(0.0,seconds-travel/1200.0):0.0;
      if(fall){const double vx=Engine::tilt(raw)/2048.0;deathX+=vx*frameSeconds;while(deathX<0)deathX+=320;while(deathX>=320)deathX-=320;if(vx>0)deathLeft=false;else if(vx<0)deathLeft=true;}
      const bool fallFinished=fall&&scroll>=travel&&fallY>=view+65.0/1.5+2.0;
      if(!sprites){loadSprites();if(spriteOK)buildAtlas();if(!spriteOK||!atlasOK){lastReport=assetError.isEmpty()?QString("Unknown sprite initialization error"):assetError;emit surfaceTapped();}}
      if(!clearOnly&&renderMode!=3&&spriteOK)prepareNativeBackground();
      if(!clearOnly&&spriteOK&&(renderMode==0||renderMode==2||atlasOK)&&sprites->bind()){
        glActiveTexture(GL_TEXTURE0);sprites->disableAttributeArray(opacityLoc);sprites->setAttributeValue(opacityLoc,1.0f);sprites->setUniformValue(imageLoc,0);sprites->enableAttributeArray(posLoc);sprites->enableAttributeArray(uvLoc);
        glDisable(GL_BLEND);float scale=width()/320.f;
        if(renderMode!=3)quad(0,0,0,width(),height());
        if(renderMode!=2){glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);vertexCount=0;
          double alpha=interp?sim.alpha():1;
          double cam=sim.oldCamera+(sim.camera-sim.oldCamera)*alpha-scroll*2048.0;
          // Clip the departing scene so old offscreen platforms cannot scroll into view.
          int cut=fall?qBound(0,int(scroll*scale),height()):0;
          if(fall){glEnable(GL_SCISSOR_TEST);glScissor(0,cut,width(),height()-cut);}
          if(!fall||cut<height()){
          drawObjects(true,alpha,cam,scale);
          for(int i=0;i<sim.count;++i){const Engine::Platform &p=sim.p[i];float px=float((p.oldX+(p.x-p.oldX)*alpha)/2048.0)*scale-28.5f*scale;float py=height()-float((p.oldY+(p.y-p.oldY)*alpha-cam)/2048.0)*scale;
            if(py>height()+10||py< -60)continue;
            if(p.spent&&(p.kind!=Engine::White||p.age>=166*2048/1000))continue;int id=p.kind==Engine::Brown?5:p.kind==Engine::Blue?4:p.kind==Engine::White?20:p.kind==Engine::Vertical?21:p.kind==Engine::Red?22+p.state:3;float h=15*scale;
            if(p.broken){id=p.age<34*2048/1000?6:p.age<68*2048/1000?7:8;h=atlasRects[id].height()/1.5f*scale;}
            float opacity=p.kind==Engine::White&&p.spent?qMax(0.f,1.f-p.age/(166.f*2048/1000)):1.f;if(p.kind==Engine::Red&&p.state>=5){int elapsed=p.age+(p.state>=6?55*2048/1000:0)+(p.state>=7?55*2048/1000:0);opacity=qMax(0.f,1.f-elapsed/(332.f*2048/1000));}append(id,px,py,57*scale,h,false,0,opacity);
            if(p.attachment){int aid=p.attachment==Engine::Jet?70:p.attachment==Engine::Propeller?80:p.attachment==Engine::Shoes?88:p.attachment==Engine::Shield?84:p.attachment==1?30:p.attachment==2?31:p.attachAge==0?33:p.attachAge<81?32:p.attachAge<162?33:34;float aw=atlasRects[aid].width()/1.5f*scale,ah=atlasRects[aid].height()/1.5f*scale;append(aid,px+28.5f*scale+p.offset/2048.f*scale-aw/2,py-ah+2,aw,ah);}
          }
          drawObjects(false,alpha,cam,scale);
          }
          if(fall){flushAtlas();vertexCount=0;glDisable(GL_SCISSOR_TEST);
            // Results enter from below only after the empty section reaches the viewport.
            if(scroll>view)drawResultOverlay(1.f,float(travel-scroll)*scale);
          }
          float x=(sim.oldX+(sim.x-sim.oldX)*alpha)/2048.0*scale,y=height()-(sim.oldY+(sim.y-sim.oldY)*alpha-cam)/2048.0*scale;
          if(fall){
            x=float(deathX)*scale;y=float(fallY)*scale;
            float w=65.f/1.5f*scale;
            for(int j=-1;j<=1;++j){float px=x+j*width()-w/2+(deathLeft?-11:11)/1.5f*scale;if(px+w>0&&px<width())append(1,px,y-w,w,w,!deathLeft);}
            if(sim.hit&&y-w<height())objectSprite(67+int(seconds*12)%3,x,y-w,scale);
          }else{
          if(sim.shieldAge>=0){int frame=(sim.ticks/5)%4;if(sim.shieldAge<=8533||frame<3)objectSprite(85+frame%3,x,y-32/1.5f*scale,scale);}
          float w=65.f/1.5f*scale,h=sim.vy>480*2048?w*59/65:w;
          if(sim.captureType){float f=qMax(.3f,1.f-sim.captureAge/(sim.captureType==4?650.f:1100.f));w*=f;h*=f;}
          if(sim.shotCount&&sim.shotAge<1024&&!sim.captureType&&!sim.hit&&!sim.flight){int id=sim.vy>480*2048?64:65;objectSprite(id,x,y,scale,false,true);const Engine::Shot &shot=sim.shots[sim.shotCount-1];float nw=atlasRects[66].width()/1.5f*scale,nh=atlasRects[66].height()/1.5f*scale;append(66,x-nw/2,y-atlasRects[id].height()/1.5f*scale-nh/2,nw,nh,false,atan2(float(shot.vx),1200.f*2048));}else{
          for(int j=-1;j<=1;++j){float px=x+j*width()-w/2+(sim.left?-11:11)/1.5f*scale;if(px+w>0&&px<width())append(sim.vy>480*2048?2:1,px,y-h,w,h,!sim.left,sim.rotation?sim.rotationDir*sim.rotation/2048.f*11.38827f:0);}
          }
          if(sim.flight==Engine::Jet){int id=71+(sim.flightPhase==0&&sim.flightAge<=61?0:sim.flightPhase==2&&sim.flightAge>102?6:3)+(sim.ticks/5)%3;float iw=atlasRects[id].width()/1.5f*scale,ih=atlasRects[id].height()/1.5f*scale;append(id,x+(sim.left?1:-1)*28/1.5f*scale-iw/2,y-57/1.5f*scale,iw,ih,!sim.left);}
          if(sim.flight==Engine::Propeller){for(int j=-1;j<=1;++j){float hx=x+j*width();if(hx+20*scale>0&&hx-20*scale<width())objectSprite(81+(sim.ticks/5)%3,hx,y-h+8*scale+1.0f,scale,!sim.left,true);}}
          if(sim.shoes){int f=sim.vy>=860*2048?3:sim.vy>=820*2048?2:sim.vy>=800*2048?1:0;int id=(sim.shotCount&&sim.shotAge<1024&&!sim.flight)?92+f:88+f;float iw=atlasRects[id].width()/1.5f*scale,ih=atlasRects[id].height()/1.5f*scale;float shoeX=x-iw/2+((sim.shotCount&&sim.shotAge<1024&&!sim.flight)?0.f:(sim.left?-2.5f:2.5f)*scale/1.125f);float shoeY=y-8.5f*scale+1.5f*scale/1.125f;append(id,shoeX,shoeY,iw,ih,!sim.left);}
          for(int i=0;i<3;++i){const Engine::Detached &d=sim.detached[i];if(!d.type)continue;int id=d.type==Engine::Jet?79:d.type==Engine::Propeller?80:88;float iw=atlasRects[id].width()/1.5f*scale,ih=atlasRects[id].height()/1.5f*scale;append(id,(d.oldX+(d.x-d.oldX)*alpha)/2048.f*scale-iw/2,height()-(d.oldY+(d.y-d.oldY)*alpha-cam)/2048.f*scale-ih/2,iw,ih,!d.left,d.age/2048.f*2.5f*(d.left?1:-1));}
          if(sim.hit)objectSprite(67+(sim.ticks*11/64)%3,x,y-h,scale);
          for(int i=0;i<sim.shotCount;++i){const Engine::Shot &a=sim.shots[i];objectSprite(63,(a.oldX+(a.x-a.oldX)*alpha)/2048.f*scale,height()-(a.oldY+(a.y-a.oldY)*alpha-cam)/2048.f*scale,scale);}
          // HUD uses the same atlas; no QPainter or text-widget updates during play.
          append(96,0,0,width(),65.f*scale/1.5f);
          char digits[24];int n=0;int64_t score=sim.score();do{digits[n++]=char(score%10);score/=10;}while(score&&n<24);
          const int advances[]={19,9,22,20,17,21,20,20,18,16};float hx=width()/16.f;for(int k=0;k<n;++k){int d=digits[n-1-k];append(9+d,hx-3,4,32,32);hx+=advances[d];}append(35,width()-38,4,24,28);
          
          }
          if(renderMode!=0||fall)flushAtlas();
        }
        sprites->disableAttributeArray(posLoc);sprites->disableAttributeArray(uvLoc);sprites->release();glDisable(GL_BLEND);
      }
      GLenum err=glGetError();qint64 beforeSwap=clock.nowNs();swapBuffers();qint64 end=clock.nowNs();
      if(sim.dead&&(!fall||fallFinished)&&!deathNotified){deathNotified=true;emit gameEnded(qint64(sim.score()));}
      if(frozen||sim.dead)return;
      if(warmUntil){if(end>=warmUntil){warmUntil=0;resetStats();}return;}
      drawSum+=beforeSwap-now;swapSum+=end-beforeSwap;if(lastEnd)idleSum+=now-lastEnd;lastEnd=end;
      if(prevPaint){qint64 gap=now-prevPaint;sum+=gap;if(gap>maxGap)maxGap=gap;if(gap>25000000LL)++slowFrames;}prevPaint=now;++frames;
      if(!frozen&&end-report>=(30000000000LL)){double n=frames*1000000.0;lastReport=QString("%1 FPS | %3 | GL 0x%4\nDraw %5 Swap %6 Idle %7 ms\nMax %8 ms | >25ms %9\n%2ms G%10 I:%11 S:%12 N:%13 %14\n%15 | %16x%17")
      .arg(frames*1e9/double(end-report),0,'f',1).arg(ticker.interval()).arg(modeName()).arg((unsigned)err,0,16).arg(drawSum/n,0,'f',2).arg(swapSum/n,0,'f',2).arg(idleSum/n,0,'f',2).arg(maxGap/1e6,0,'f',1).arg(slowFrames).arg(gain).arg(interp?"on":"off").arg(sensorOn?"on":"off").arg(sim.count).arg("30s").arg(useNativeBg?(nativeOK?"Native BG":"Native BG FAIL"):"Source BG").arg(width()).arg(height());if(debugLoggingEnabled())audioLog(lastReport+" | "+audio.status());report=end;frames=0;sum=maxGap=drawSum=swapSum=idleSum=0;slowFrames=0;}

    }
private slots: void sensorReading(){if(sensorClock.isValid())++sensorEvents;}
    void tick(){if(stage==3&&isVisible())updateGL();}
public:
    void resetSensorMeasure(){sensorEvents=0;touchPresses=0;measuredHz=0;sensorClock.start();}
    void endSensorMeasure(){if(sensorClock.isValid()){qint64 ms=sensorClock.elapsed();measuredHz=ms>0?sensorEvents*1000.0/ms:0;sensorClock.invalidate();audioLog(QString("Sensor delivery: %1 Hz (%2 events)").arg(measuredHz,0,'f',1).arg(sensorEvents));}}
    void resetDebugModes(){frameInterval=1;audioLimit=1024;audio.setLimit(audioLimit);}
    void cycleFrame(){frameInterval=frameInterval==1?0:1;}
    void cycleAudio(){
#ifdef DEVSOUND_AUDIO
      audioLimit=audioLimit==3072?2048:audioLimit==2048?1536:audioLimit==1536?1024:audioLimit==1024?0:3072;audio.setLimit(audioLimit);
#endif
    }
    QString modes()const{
#ifdef DEVSOUND_AUDIO
      return QString("Next run: timer %1 ms | audio %2").arg(frameInterval).arg(audioLimit?QString("%1 B cap").arg(audioLimit):QString("full"));
#else
      return QString("Next run: timer %1 ms | audio cap unavailable").arg(frameInterval);
#endif
    }
    QString memoryText()const{
#ifdef Q_OS_SYMBIAN
      TInt freeRam=0;if(HAL::Get(HALData::EMemoryRAMFree,freeRam)==KErrNone)return QString("System free RAM: %1 MiB").arg(freeRam/1048576.0,0,'f',1);
#endif
      return "System free RAM: unavailable";}
    void beginWarmup(){if(debugLoggingEnabled())audioLog("1.0.0 | "+modes()+" | "+memoryText());lastReport.clear();resetStats();warmUntil=report+5000000000LL;}
    QString reportText()const{return (lastReport.isEmpty()?QString("Collecting performance data (30 seconds after warmup)."):lastReport)+"\n"+const_cast<GameAudio&>(audio).status()+"\n"+startupTiming+"\n"+deviceDetails+"\n"+details+QString("\nSensor delivered %1 Hz (%2 events)\nBG: %3 | 1.0.0\n").arg(sensorClock.isValid()&&sensorClock.elapsed()>0?sensorEvents*1000.0/sensorClock.elapsed():measuredHz,0,'f',1).arg(sensorEvents).arg(bgPath)+memoryText()+QString("\nGame presses: %1").arg(touchPresses)+"\n"+modes();}
    bool isDead()const{return sim.dead;}
    qint64 finalScore()const{return qint64(sim.score());}
    void setResultMenu(AlphaMenu *m){resultMenu=m;}
    bool showingResult()const{return resultScreen;}
    void leaveResult(){resultScreen=false;resultDirty=true;resultValid=false;if(resultMenu)resultMenu->beginResult();}
    bool finishGame(){endSensorMeasure();ticker.stop();if(sensorOn)sensor.stop();resultScreen=true;if(deathStart<0||!resultValid){resultDirty=true;if(resultMenu)resultMenu->beginResult();}if(isVisible())updateGL();return resultValid;}
    void suspendDeath(){deathPausedAt=clock.nowNs();ticker.stop();audio.pauseAudio();endSensorMeasure();if(sensorOn)sensor.stop();}
    void resumeDeath(){qint64 now=clock.nowNs();if(deathStart>=0&&deathPausedAt>=0)deathStart+=now-deathPausedAt;deathPausedAt=-1;if(sensorOn)sensorOn=sensor.start();last=now;ticker.start(frameInterval);}

    void stopFinishedAudio(){audio.pauseAudio();}
    void pauseGame(){endSensorMeasure();ticker.stop();audio.pauseAudio();sim.warnMonster=sim.warnUfo=false;if(sensorOn)sensor.stop();}
    void resumeGame(){resetSensorMeasure();if(soundEnabled){audio.setLimit(audioLimit);audio.resumeAudio();if(sim.flight==Engine::Jet||sim.flight==Engine::Propeller){int elapsed=sim.flightAge;for(int phase=0;phase<sim.flightPhase;++phase)elapsed+=sim.flight==Engine::Jet?2048:(phase==0?2730:phase==1?3072:1024);audio.restoreFlight(sim.flight==Engine::Jet?8:13,int((qint64(elapsed)*44100)/Engine::F));}}if(sensorOn)sensorOn=sensor.start();last=clock.nowNs();resetStats();warmUntil=report+5000000000LL;ticker.start(frameInterval);}
    void suspendForFull(){ticker.stop();sensor.stop();capture=false;warmUntil=0;frozen=true;}
    void resumeAfterFull(){if(sensorOn)sensorOn=sensor.start();last=clock.nowNs();resetStats();ticker.start();frozen=true;}
    void copyConfiguration(const Probe &other){gain=other.gain;interp=other.interp;clearOnly=other.clearOnly;renderMode=other.renderMode;loadCount=other.loadCount;useNativeBg=other.useNativeBg;ticker.setInterval(other.ticker.interval());if(other.sensorOn){sensor.setDataRate(60);sensorOn=sensor.start();}}
    void setPreferences(bool sound,int sensitivity,int aim){soundEnabled=sound;gain=sensitivity;sim.aimMode=aim;}
    QElapsedTimer loadingClock; int loadingTextW,loadingTextH; QString startupTiming;
    bool preloadStep(int step){QElapsedTimer timer;timer.start();makeCurrent();if(step==0){if(!sprites)loadSprites();}else if(step==1){if(spriteOK&&!atlasOK)buildAtlas();}else if(step==2){if(spriteOK&&atlasOK)prepareNativeBackground();}doneCurrent();if(step==3){audio.load();audio.setLimit(audioLimit);}QString line=QString("Startup %1: %2 ms").arg(step).arg(timer.elapsed());startupTiming+=line+"\n";audioLog(line);return spriteOK&&(step<1||atlasOK)&&(step<2||nativeOK);}
    void drawLoading(){if(!loadingClock.isValid())loadingClock.start();if(!sprites){QElapsedTimer t;t.start();loadSprites();QString line=QString("Startup base GL: %1 ms").arg(t.elapsed());startupTiming+=line+"\n";audioLog(line);}if(spriteOK&&sprites->bind()){glActiveTexture(GL_TEXTURE0);sprites->disableAttributeArray(opacityLoc);sprites->setAttributeValue(opacityLoc,1.f);sprites->setUniformValue(imageLoc,0);sprites->enableAttributeArray(posLoc);sprites->enableAttributeArray(uvLoc);glDisable(GL_BLEND);quad(0,0,0,width(),height());glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);float sx=width()/360.f,sy=height()/640.f;double t=std::fmod(loadingClock.elapsed()/1000.0,1.296296296);float rise=(560*t-432*t*t)*1.125f;quad(3,148*sx,320*sy,64*sx,17*sy);quad(1,156*sx,(271-rise)*sy,49*sx,49*sy);float w=qMin(260,loadingTextW),h=w*loadingTextH/qMax(1,loadingTextW);quad(4,(180-w/2)*sx,(480-h/2)*sy,w*sx,h*sy);sprites->disableAttributeArray(posLoc);sprites->disableAttributeArray(uvLoc);sprites->release();glDisable(GL_BLEND);}swapBuffers();}
    QString preloadError()const{return assetError.isEmpty()?QString("Background preparation failed"):assetError;}
    void startStandalone(){leaveResult();deathPausedAt=-1;resetSensorMeasure();sensor.setDataRate(60);sensorOn=sensor.start();deathNotified=false;deathStart=-1;audio.clear();audio.load();audio.setLimit(audioLimit);if(soundEnabled)audio.resumeAudio();stage=3;sim.reset(uint32_t(QDateTime::currentDateTime().toTime_t()));clock.start();last=report=clock.nowNs();resetStats();warmUntil=report+5000000000LL;ticker.start(frameInterval);}
    bool readyForFull() const{return isValid()&&isVisible()&&width()==360&&height()==640;}
    void cancelCapture(){if(stage!=3)return;capture=false;frozen=false;warmUntil=0;if(stage==3&&!ticker.isActive()){last=clock.nowNs();ticker.start();}resetStats();}
    void stopIncompleteCapture(){if(capture){cancelCapture();label->setText("Fullscreen sample cancelled; repeat for 15s.");}}
    void toggleNativeBg(){if(stage!=3)return;cancelCapture();useNativeBg=!useNativeBg;nativeW=nativeH=0;}
    bool animated() const{return stage==3;}
    void changeMode(){if(stage!=3)return;cancelCapture();clearOnly=false;renderMode=(renderMode+1)%4;}
    void changeLoad(){if(stage!=3)return;cancelCapture();loadCount=loadCount==6?30:loadCount==30?90:6;}
    void sample(){if(stage!=3)return;if(capture){cancelCapture();return;}if(!ticker.isActive()){last=clock.nowNs();ticker.start();}label->setText(QString("Measuring 15s: %1 | N:%2 | sensor %3").arg(modeName()).arg(loadCount).arg(sensorOn?"on":"off"));capture=true;frozen=false;resetStats();warmUntil=report+5000000000LL;}
    void toggleSensor(){cancelCapture();if(sensorOn){sensor.stop();sensorOn=false;}else{sensor.setDataRate(60);sensorOn=sensor.start();}} void changeGain(){cancelCapture();gain=gain==100?150:gain==150?200:100;} void changeInterp(){cancelCapture();interp=!interp;} void resetStats(){report=clock.nowNs();frames=slowFrames=0;prevPaint=lastEnd=sum=maxGap=drawSum=swapSum=idleSum=0;} void changeTimer(){if(stage!=3)return;cancelCapture();ticker.setInterval(ticker.interval()==1?16:ticker.interval()==16?0:1);resetStats();label->setText(QString("Pace %1 ms - measuring").arg(ticker.interval()));} void toggleClear(){if(stage!=3)return;cancelCapture();clearOnly=!clearOnly;resetStats();label->setText(clearOnly?"Clear-only - measuring":"Sprites - measuring");}
    QString lastReport; QGLShaderProgram *program; QLabel *label; int stage; bool shaderOK; QString details,deviceDetails;
public:
    Probe(QLabel *l,QWidget *parent=0):QGLWidget(formatForProbe(),parent),resultMenu(0),resultTex(0),resultScreen(false),resultDirty(true),resultValid(false),deathPausedAt(-1),deathX(0),deathY0(0),deathLeft(true),frameInterval(1),audioLimit(1024),sensorEvents(0),touchPresses(0),measuredHz(0),soundEnabled(true),deathNotified(false),deathStart(-1),sprites(0),spriteOK(false),sensorOn(false),interp(true),gain(200),frames(0),last(0),report(0),prevPaint(0),sum(0),maxGap(0),drawSum(0),swapSum(0),idleSum(0),lastEnd(0),slowFrames(0),clearOnly(false),atlas(0),nativeBg(0),nativeW(0),nativeH(0),useNativeBg(true),nativeOK(false),atlasW(0),atlasH(0),posLoc(-1),uvLoc(-1),imageLoc(-1),opacityLoc(-1),vertexOpacity(1),atlasOK(false),capture(false),frozen(false),warmUntil(0),renderMode(1),loadCount(6),vertexCount(0),program(0),label(l),stage(0),shaderOK(false),loadingTextW(0),loadingTextH(0){setAutoBufferSwap(false);setMinimumHeight(100);for(int i=0;i<5;++i)tex[i]=0;connect(&ticker,SIGNAL(timeout()),this,SLOT(tick()));connect(&sensor,SIGNAL(readingChanged()),this,SLOT(sensorReading()));}
    ~Probe(){ticker.stop();sensor.stop();if(isValid()){makeCurrent();delete program;delete sprites;glDeleteTextures(5,tex);if(atlas)glDeleteTextures(1,&atlas);if(nativeBg)glDeleteTextures(1,&nativeBg);if(resultTex)glDeleteTextures(1,&resultTex);}}
    static QGLFormat formatForProbe(){QGLFormat f;f.setDoubleBuffer(true);f.setDepth(false);f.setSampleBuffers(false);f.setSwapInterval(1);return f;}
    void next(){capture=false;frozen=false;warmUntil=0;ticker.stop();stage=(stage+1)%4;if(stage==3){clock.start();last=report=clock.nowNs();resetStats();ticker.start(frameInterval);}else{sensor.stop();sensorOn=false;}updateGL();}
signals:
    void surfaceTapped();
    void sampleFinished();
    void gameEnded(qint64 score);
protected:
    void mousePressEvent(QMouseEvent *event){if(resultScreen&&resultMenu){resultMenu->resultPress(event->pos());resultDirty=true;updateGL();event->accept();return;}++touchPresses;event->accept();if(sim.dead)return;if(event->y()<50&&event->x()>width()-60)emit surfaceTapped();else sim.requestFire(int(1200.0*2048*(2.0*event->x()/qMax(1,width())-1.0)));}
    void mouseReleaseEvent(QMouseEvent *event){if(resultScreen&&resultMenu){resultMenu->resultRelease(event->pos());resultDirty=true;if(resultScreen)updateGL();event->accept();return;}QGLWidget::mouseReleaseEvent(event);}
    void initializeGL(){const char *v=(const char*)glGetString(GL_VERSION);const char *r=(const char*)glGetString(GL_RENDERER);details=QString("GL %1 / %2").arg(v?QString::fromLatin1(v):"unknown").arg(r?QString::fromLatin1(r):"unknown");QSystemDeviceInfo info;deviceDetails=QString("Device: %1 %2").arg(info.manufacturer()).arg(info.model());audioLog(deviceDetails+" | "+details);}
    void resizeGL(int w,int h){glViewport(0,0,w,h);}
    void paintGL(){
        if(stage==3&&!ticker.isActive()&&!resultScreen)return;
        glViewport(0,0,width(),height());glDisable(GL_SCISSOR_TEST);glDisable(GL_DEPTH_TEST);glClearColor(.97f,.95f,.88f,1);glClear(GL_COLOR_BUFFER_BIT);
        if(stage==3){if(resultScreen)paintResult();else if(ticker.isActive())gamePaint();return;} if(stage==0){drawLoading();return;} QString msg=details+QString(" | stage %1").arg(stage);
        if(stage==2){
            if(!program){program=new QGLShaderProgram(this);shaderOK=program->addShaderFromSourceCode(QGLShader::Vertex,"attribute vec2 pos; void main(){gl_Position=vec4(pos,0.0,1.0);}")&&program->addShaderFromSourceCode(QGLShader::Fragment,"#ifdef GL_ES\nprecision mediump float;\n#endif\nvoid main(){gl_FragColor=vec4(1.0,0.1,0.1,1.0);}")&&program->link();}
            if(shaderOK&&program->bind()){GLfloat p[]={0,0.8f,-0.8f,-0.8f,0.8f,-0.8f};program->enableAttributeArray("pos");program->setAttributeArray("pos",p,2);glDrawArrays(GL_TRIANGLES,0,3);program->disableAttributeArray("pos");program->release();msg+=" | shader OK";}else msg+=" | shader FAIL: "+program->log();
        }
        msg+=QString(" | GL error 0x%1").arg((unsigned)glGetError(),0,16);swapBuffers();label->setText(msg);
    }
};

// Static menu layer, never paints during gameplay. Persistent GL child.
class Window : public QWidget {
 Q_OBJECT
 QLabel *status; Probe *probe; AlphaMenu *menu; QTimer loadingFrames; int preloadStage; QElapsedTimer startupClock; QTimer startup,deactivateDelay,transitionGuard,awakeTimer,deathAudioTimer,focusTimer; QSystemScreenSaver saver; QSettings settings;
 bool running,started,hasRun,sound,tutorial,foreground,focusEstablished,deathSuspended,backgrounded,windowFocusSeen,windowFocused; int awakeMode, activeAwakeMode, focusMisses, nativeFocusState, lastOwnGroup, lastFocusGroup; unsigned awakeTicks, deactivations, seenWsFocusSerial; int inactivitySeconds; bool inhibitedAtTick, foregroundAtTick; int gain,aim,tutorialStep; QList<qint64> scores; QStringList scoreNames; QString playerName; qint64 lastScore;
 void showMenu(int page){if(probe&&probe->showingResult()){probe->leaveResult();probe->hide();}menu->setData(sound,gain,scores,lastScore,aim,tutorial,tutorialStep,scoreNames,playerName);menu->setDebugMode(debugLoggingEnabled());menu->setPage(page);menu->show();menu->raise();menu->setForeground(!backgrounded);}
 void setDebugMode(bool enabled){if(!enabled){if(debugLoggingEnabled())audioLog("Debug mode disabled");debugLoggingEnabled()=false;awakeMode=1;if(probe)probe->resetDebugModes();}else{debugLoggingEnabled()=true;audioLog("Doodle Jump 1.0.0 | Debug mode enabled");if(probe)audioLog(probe->reportText());}}
 void saveSettings(){settings.setValue("debugMode",debugLoggingEnabled());settings.setValue("sound",sound);settings.setValue("aim",aim);settings.setValue("tutorial",tutorial);settings.setValue("gain",gain);QStringList list;for(int i=0;i<scores.size();++i)list<<QString::number(scores[i]);settings.setValue("scores",list);settings.setValue("scoreNames",scoreNames);settings.setValue("playerName",playerName);settings.sync();}
 void insertScore(qint64 score,const QString& name){int i=0;while(i<scores.size()&&scores[i]>=score)++i;scores.insert(i,score);scoreNames.insert(i,name.isEmpty()?QString("Player"):name.left(8));while(scores.size()>10){scores.removeLast();scoreNames.removeLast();}}
 void stopGame(){if(debugLoggingEnabled())audioLog(diagnosticText());deactivateDelay.stop();running=false;awakeTimer.stop();saver.setScreenSaverInhibited(false);probe->pauseGame();probe->hide();}
 void play(bool fresh){foreground=true;windowFocused=true;deathAudioTimer.stop();deathSuspended=false;probe->leaveResult();menu->setData(sound,gain,scores,lastScore,aim,tutorial,tutorialStep,scoreNames,playerName);if(fresh&&hasRun)probe->stopFinishedAudio();deactivateDelay.stop();transitionGuard.start(1500);menu->hide();status->hide();probe->setPreferences(sound,gain,aim);probe->show();running=true;if(fresh){probe->startStandalone();hasRun=true;}else probe->resumeGame();probe->setPreferences(sound,gain,aim);probe->beginWarmup();activeAwakeMode=awakeMode;awakeTicks=0;deactivations=0;inactivitySeconds=-1;inhibitedAtTick=false;foregroundAtTick=foreground;renewAwake();awakeTimer.start(1000);focusMisses=0;nativeFocusState=-1;focusEstablished=false;focusTimer.start(200);}
public:
 Window():status(new QLabel("Loading...",this)),probe(0),menu(new AlphaMenu(this)),preloadStage(0),settings("DoodleJumpPort","Alpha01"),running(false),started(false),hasRun(false),sound(true),tutorial(true),foreground(true),focusEstablished(false),deathSuspended(false),backgrounded(false),windowFocusSeen(false),windowFocused(true),awakeMode(1),activeAwakeMode(1),focusMisses(0),nativeFocusState(-1),lastOwnGroup(0),lastFocusGroup(0),awakeTicks(0),deactivations(0),seenWsFocusSerial(0),inactivitySeconds(-1),inhibitedAtTick(false),foregroundAtTick(false),gain(200),aim(0),tutorialStep(0),lastScore(0){
   setAttribute(Qt::WA_OpaquePaintEvent);setAutoFillBackground(false);status->hide();sound=settings.value("sound",true).toBool();aim=qBound(0,settings.value("aim",0).toInt(),2);tutorial=settings.value("tutorial",true).toBool();gain=settings.value("gain",200).toInt();if(gain<100||gain>250||gain%50)gain=200;playerName=settings.value("playerName","Player").toString().trimmed().left(8);if(playerName.isEmpty())playerName="Player";QStringList list=settings.value("scores").toStringList(), names=settings.value("scoreNames").toStringList();for(int i=0;i<list.size()&&i<10;++i){bool ok=false;qint64 n=list[i].toLongLong(&ok);if(ok&&n>=0)insertScore(n,names.value(i,"Player"));}
   deathAudioTimer.setSingleShot(true);connect(&deathAudioTimer,SIGNAL(timeout()),this,SLOT(stopDeathAudio()));startup.setSingleShot(true);deactivateDelay.setSingleShot(true);transitionGuard.setSingleShot(true);connect(&startup,SIGNAL(timeout()),this,SLOT(begin()));connect(&deactivateDelay,SIGNAL(timeout()),this,SLOT(checkFocus()));connect(&focusTimer,SIGNAL(timeout()),this,SLOT(checkFocus()));connect(&awakeTimer,SIGNAL(timeout()),this,SLOT(renewAwake()));connect(menu,SIGNAL(action(int)),this,SLOT(menuAction(int)));qApp->installEventFilter(this);showMenu(AlphaMenu::Loading);
 }
 ~Window(){focusTimer.stop();loadingFrames.stop();startup.stop();deactivateDelay.stop();transitionGuard.stop();awakeTimer.stop();deathAudioTimer.stop();saver.setScreenSaverInhibited(false);qApp->removeEventFilter(this);delete probe;probe=0;}
 void schedule(){startup.start(300);}
protected:
 void resizeEvent(QResizeEvent *e){QWidget::resizeEvent(e);status->setGeometry(rect());menu->setGeometry(rect());if(probe)probe->setGeometry(rect());}
 void paintEvent(QPaintEvent*){QPainter p(this);p.fillRect(rect(),Qt::black);}
 bool eventFilter(QObject *o,QEvent *e){
   if(e->type()==QEvent::ApplicationActivate){if(!foreground)audioLog("Qt application activate");foreground=true;windowFocused=true;if(wsFocusEvent==0)wsFocusEvent=-1;deactivateDelay.start(200);}
   if(o==this&&e->type()==QEvent::WindowActivate){audioLog("Qt window activate");windowFocusSeen=true;windowFocused=true;foreground=true;if(wsFocusEvent==0)wsFocusEvent=-1;deactivateDelay.start(200);}
   if(o==this&&e->type()==QEvent::WindowDeactivate){audioLog("Qt window deactivate");windowFocusSeen=true;windowFocused=false;if(started)deactivateDelay.start(300);}
   if(o==this&&e->type()==QEvent::WindowStateChange&&started)deactivateDelay.start(1);
   if(e->type()==QEvent::ApplicationDeactivate){if(foreground)audioLog("Qt application deactivate");foreground=false;if(started&&(running||deathAudioTimer.isActive())){++deactivations;deactivateDelay.start(transitionGuard.isActive()?1500:300);}}
   return QWidget::eventFilter(o,e);
 }
 int nativeFocus(){
#ifdef Q_OS_SYMBIAN
   CCoeEnv *env=CCoeEnv::Static();
   if(env){const TInt own=env->RootWin().Identifier();const TInt focused=env->WsSession().GetFocusWindowGroup();if(own!=lastOwnGroup||focused!=lastFocusGroup){lastOwnGroup=own;lastFocusGroup=focused;audioLog(QString("WS groups own=%1 focus=%2").arg(own).arg(focused));}if(own!=0)return own==focused?1:0;}
#endif
   return -1;
 }
 QString awakeName(int mode) const {return mode==0?"legacy":mode==1?"combined":"native only";}
 QString diagnosticText(){return probe->reportText()+QString("\nAwake: %1 | next %2\nInactive %3 s | inhibited %4").arg(awakeName(activeAwakeMode)).arg(awakeName(awakeMode)).arg(inactivitySeconds).arg(inhibitedAtTick?"yes":"no")+QString("\nNative focus: %1 | Qt app %2 | window %3 | BG %4 | WS %5/%6").arg(nativeFocusState<0?"unknown":nativeFocusState?"own":"other").arg(foreground?"on":"off").arg(!windowFocusSeen?"unknown":windowFocused?"on":"off").arg(backgrounded?"yes":"no").arg(wsFocusEvent).arg(wsFocusSerial);}
private slots:
 void checkFocus(){
   if(!started)return;
   nativeFocusState=nativeFocus();
   if(seenWsFocusSerial!=wsFocusSerial){seenWsFocusSerial=wsFocusSerial;if(wsFocusEvent==1){foreground=true;windowFocused=true;}}
   const bool hidden=isMinimized()||!isVisible();
   if(nativeFocusState==1)focusEstablished=true;
   // A real loss of either application or top-level focus must not be masked by an own-group report.
   const bool lost=hidden||nativeFocusState==0||wsFocusEvent==0||!foreground||(windowFocusSeen&&!windowFocused);
   if(!hidden&&transitionGuard.isActive()){focusMisses=0;return;}
   if(!lost){focusMisses=0;if(backgrounded){backgrounded=false;menu->setForeground(true);audioLog("Foreground restored");if(deathSuspended&&running){deathSuspended=false;probe->resumeDeath();renewAwake();awakeTimer.start(1000);}}return;}
   if(!hidden&&focusMisses<2)++focusMisses;
   if(!hidden&&focusMisses<2)return;
   if(backgrounded)return;
   backgrounded=true;menu->setForeground(false);audioLog(QString("Confirmed background: native %1 app %2 window %3 hidden %4").arg(nativeFocusState).arg(foreground).arg(windowFocused).arg(hidden));
   if(running&&probe->isDead()){deathSuspended=true;awakeTimer.stop();saver.setScreenSaverInhibited(false);probe->suspendDeath();}
   else if(running)pause();
   else stopDeathAudio();
 }
 void renewAwake(){if(!running||!isVisible()||backgrounded)return;
   ++awakeTicks;foregroundAtTick=foreground;
   if(activeAwakeMode!=2)saver.setScreenSaverInhibited(true);
#ifdef Q_OS_SYMBIAN
   inactivitySeconds=User::InactivityTime().Int();
   if(activeAwakeMode!=0)User::ResetInactivityTime();
#endif
   inhibitedAtTick=saver.screenSaverInhibited();
 }
 void begin(){if(probe)return;startupClock.start();probe=new Probe(status,this);probe->setResultMenu(menu);probe->setGeometry(rect());probe->show();menu->hide();loadingFrames.setInterval(16);connect(&loadingFrames,SIGNAL(timeout()),probe,SLOT(updateGL()));loadingFrames.start();connect(probe,SIGNAL(surfaceTapped()),this,SLOT(pause()),Qt::QueuedConnection);connect(probe,SIGNAL(gameEnded(qint64)),this,SLOT(ended(qint64)),Qt::QueuedConnection);disconnect(&startup,SIGNAL(timeout()),this,SLOT(begin()));connect(&startup,SIGNAL(timeout()),this,SLOT(launch()));startup.start(50);}
 void launch(){if(!probe->readyForFull()){loadingFrames.stop();probe->hide();menu->setDiagnostic("GL startup failed.");showMenu(AlphaMenu::Diagnostic);return;}if(preloadStage<4){if(!probe->preloadStep(preloadStage++)){loadingFrames.stop();menu->setDiagnostic(probe->preloadError());probe->hide();showMenu(AlphaMenu::Diagnostic);return;}probe->updateGL();startup.start(1);return;}loadingFrames.stop();audioLog(QString("startup total GL to menu: %1 ms").arg(startupClock.elapsed()));probe->hide();started=true;showMenu(AlphaMenu::Main);focusTimer.start(200);}
 void pause(){if(!running||probe->isDead())return;stopGame();showMenu(AlphaMenu::Paused);}
 void stopDeathAudio(){deathAudioTimer.stop();if(!running){deactivateDelay.stop();if(probe)probe->stopFinishedAudio();}}
 void ended(qint64 score){if(!running)return;deactivateDelay.stop();running=false;awakeTimer.stop();saver.setScreenSaverInhibited(false);deathSuspended=false;lastScore=score;insertScore(score,playerName);saveSettings();menu->setData(sound,gain,scores,lastScore,aim,tutorial,tutorialStep,scoreNames,playerName);if(!probe->finishGame()){audioLog("Results GL fallback to menu");showMenu(AlphaMenu::Over);}if(backgrounded)probe->stopFinishedAudio();else deathAudioTimer.start(1800);}
 void menuAction(int action){if(action==AlphaMenu::Quit){qApp->quit();return;}if(!started||backgrounded)return;switch(action){case AlphaMenu::Play:if(tutorial){tutorialStep=0;showMenu(AlphaMenu::Tutorial);}else play(true);break;case AlphaMenu::NextTutorial:if(++tutorialStep>=3){tutorial=false;saveSettings();play(true);}else showMenu(AlphaMenu::Tutorial);break;case AlphaMenu::ToggleTutorial:tutorial=!tutorial;saveSettings();showMenu(AlphaMenu::Options);break;case AlphaMenu::CycleAim:aim=(aim+1)%3;saveSettings();showMenu(AlphaMenu::Options);break;case AlphaMenu::Resume:play(false);break;case AlphaMenu::Home:stopDeathAudio();showMenu(AlphaMenu::Main);break;case AlphaMenu::ShowScores:showMenu(AlphaMenu::Scores);break;case AlphaMenu::ShowOptions:showMenu(AlphaMenu::Options);break;case AlphaMenu::EditName:{bool ok=false;QString n=QInputDialog::getText(this,"Doodle Jump","Player name (8 characters)",QLineEdit::Normal,playerName,&ok).trimmed().left(8);if(ok&&!n.isEmpty()){playerName=n;saveSettings();}showMenu(AlphaMenu::Options);break;}case AlphaMenu::ResetOptions:if(QMessageBox::question(this,"Doodle Jump","Restore default settings?",QMessageBox::Yes|QMessageBox::No,QMessageBox::No)==QMessageBox::Yes){sound=true;gain=200;aim=0;tutorial=true;setDebugMode(false);saveSettings();}showMenu(AlphaMenu::Options);break;case AlphaMenu::ToggleSound:sound=!sound;saveSettings();showMenu(AlphaMenu::Options);break;case AlphaMenu::CycleGain:gain=gain==250?100:gain+50;saveSettings();showMenu(AlphaMenu::Options);break;case AlphaMenu::ToggleDebug:setDebugMode(!debugLoggingEnabled());saveSettings();showMenu(AlphaMenu::Options);break;case AlphaMenu::ShowDiagnostics:if(!debugLoggingEnabled())break;menu->setDiagnostic(diagnosticText());showMenu(AlphaMenu::Diagnostic);break;case AlphaMenu::CycleFrame:if(!debugLoggingEnabled())break;probe->cycleFrame();menu->setDiagnostic(diagnosticText());showMenu(AlphaMenu::Diagnostic);break;case AlphaMenu::CycleAudio:if(!debugLoggingEnabled())break;probe->cycleAudio();menu->setDiagnostic(diagnosticText());showMenu(AlphaMenu::Diagnostic);break;case AlphaMenu::CycleAwake:if(!debugLoggingEnabled())break;awakeMode=(awakeMode+1)%3;menu->setDiagnostic(diagnosticText());showMenu(AlphaMenu::Diagnostic);break;case AlphaMenu::BackPause:showMenu(AlphaMenu::Paused);break;}}
};
int main(int argc,char **argv){DoodleApplication app(argc,argv);QCoreApplication::setApplicationVersion("1.0.0");debugLoggingEnabled()=QSettings("DoodleJumpPort","Alpha01").value("debugMode",false).toBool();audioLog("1.0.0 app start");Window w;
#ifdef Q_OS_SYMBIAN
w.setAttribute(Qt::WA_LockPortraitOrientation);
#endif
w.showFullScreen();w.raise();w.activateWindow();w.schedule();int result=app.exec();audioLog("normal exit");return result;}
#include "main.moc"
