#ifndef ALPHAMENU_H
#define ALPHAMENU_H
#include <QWidget>
#include <QTimer>
#include <QElapsedTimer>
#include <QFontMetrics>
#include <cmath>
#include <QPainter>
#include <QFont>
#include <QColor>
#include <QMouseEvent>
#include <QHash>
#include <QImage>
#include <QPixmap>
#include <QList>
#include <QPair>
#include <QtAlgorithms>
#include <QStringList>
class AlphaMenu: public QWidget {
 Q_OBJECT
public:
 enum Page {Loading,Main,Paused,Over,Scores,Options,Diagnostic,Tutorial};
 enum Action {Play,Resume,Home,ShowScores,ShowOptions,ToggleSound,CycleGain,ShowDiagnostics,BackPause,Quit,CycleAim,ToggleTutorial,NextTutorial,EditName,ResetOptions,CycleFrame,CycleAudio,CycleAwake,ToggleDebug};
 AlphaMenu(QWidget *parent):QWidget(parent),pressedAction(-1),page(Loading),sound(true),debugMode(false),gain(200),lastScore(0),aim(0),tutorial(true),tutorialStep(0){setAttribute(Qt::WA_OpaquePaintEvent);animation.setInterval(16);connect(&animation,SIGNAL(timeout()),this,SLOT(animate()));elapsed.start();}
 void setPage(int p){page=p;pressedAction=-1;hits.clear();if(p==Over){elapsed.invalidate();animation.stop();}else{elapsed.restart();if(p==Loading||p==Main)animation.start();else animation.stop();}update();}
 void setData(bool s,int g,const QList<qint64>& a,qint64 last,int m,bool tut,int step,const QStringList& names,const QString& player){scoreNames=names;playerName=player;sound=s;gain=g;scores=a;lastScore=last;aim=m;tutorial=tut;tutorialStep=step;}
 void setDebugMode(bool enabled){debugMode=enabled;}
 void setDiagnostic(const QString& s){diagnostic=s;}
 void setForeground(bool active){if(active&&(page==Main||page==Loading)){if(!animation.isActive())animation.start();}else animation.stop();}
 void beginResult(){pressedAction=-1;hits.clear();}
 QImage resultImage(qint64 score){QImage im(360,640,QImage::Format_ARGB32);im.fill(0);QPainter p(&im);p.setRenderHint(QPainter::SmoothPixmapTransform);hits.clear();drawOver(p,score);p.end();return im;}
 void resultPress(const QPoint& pt){pressedAction=hitAt(pt);}
 void resultRelease(const QPoint& pt){int a=pressedAction;pressedAction=-1;if(a>=0&&hitAt(pt)==a)emit action(a);}

signals: void action(int);
private slots:
 void animate(){if(isVisible())update();else animation.stop();}
private:
 QStringList scoreNames; QString playerName; int pressedAction; QTimer animation; QElapsedTimer elapsed;
 int page; bool sound,debugMode; int gain; qint64 lastScore; QList<qint64> scores; QString diagnostic; int aim; bool tutorial; int tutorialStep; QHash<QString,QImage> cache; QPixmap menuBackground; QSize menuBackgroundSize; QList<QPair<QRect,int> > hits;
 QImage image(const QString& n){if(!cache.contains(n))cache.insert(n,QImage(n=="background"||n=="player"||n=="platform"||n.startsWith("digit")?QString(":/assets/%1.png").arg(n):QString(":/menu/%1.png").arg(n)));return cache.value(n);}
 double jumpRise()const{double t=std::fmod(elapsed.elapsed()/1000.0,1.296296296);return (560*t-432*t*t)*1.125;}
 void pic(QPainter& p,const QString& n,const QRect& r){p.drawImage(r,image(n));}
 void label(QPainter& p,const QString& n,int x,int y,int maxw=260){QImage a=image(n);if(a.isNull())return;int w=qMin(maxw,a.width()),h=a.height()*w/qMax(1,a.width());p.drawImage(QRect(x-w/2,y-h/2,w,h),a);}
 void button(QPainter& p,const QString& n,int y,int act,int x=180,int w=210){QRect r(x-w/2,y,w,48);pic(p,pressedAction==act?"pressed":"button",r);label(p,n,x,y+24,w-22);hits.append(qMakePair(r,act));}
 void plain(QPainter& p,const QString& text,const QRect& r,int px=17,int flags=Qt::AlignCenter){QFont f("Sans Serif");f.setPixelSize(px);p.setFont(f);p.setPen(QColor(45,40,32));p.drawText(r,flags,p.fontMetrics().elidedText(text,Qt::ElideRight,r.width()));}
 void number(QPainter& p,qint64 value,int x,int y){QString n=QString::number(value);int w=n.size()*20;for(int i=0;i<n.size();++i){QImage a=image(QString("digit%1").arg(n[i].digitValue()));p.drawImage(QRect(x-w/2+i*20,y,26,26),a);}}
 void scoreDigits(QPainter& p,qint64 value,const QRect& r){QString n=QString::number(value);int step=qMin(15,qMax(1,(r.width()-4)/qMax(1,n.size())));int size=step+4;int x=r.right()+1-(n.size()-1)*step-size;for(int i=0;i<n.size();++i)pic(p,QString("digit%1").arg(n[i].digitValue()),QRect(x+i*step,r.y()+(r.height()-size)/2,size,size));}
 void drawOver(QPainter& p,qint64 score){pic(p,"gameover",QRect(30,62,300,104));plain(p,playerName,QRect(40,163,280,25),17);label(p,"your_score",180,195);number(p,score,180,218);label(p,"best",180,274);number(p,scores.isEmpty()?score:qMax(score,scores.first()),180,294);button(p,"again",360,Play);button(p,"menu",420,Home);button(p,"scores",480,ShowScores);}
protected:
 void paintEvent(QPaintEvent*){QPainter p(this);p.scale(width()/360.0,height()/640.0);p.setRenderHint(QPainter::SmoothPixmapTransform);if(menuBackgroundSize!=size()||menuBackground.isNull()){menuBackgroundSize=size();QImage bg(size(),QImage::Format_RGB32);bg.fill(qRgb(247,242,220));QPainter bp(&bg);bp.setRenderHint(QPainter::SmoothPixmapTransform);bp.drawImage(bg.rect(),image("background"));bp.end();menuBackground=QPixmap::fromImage(bg);}p.drawPixmap(QRect(0,0,360,640),menuBackground);hits.clear();
 if(page==Loading){double t=std::fmod(elapsed.elapsed()/1000.0,1.296296);int rise=int((560*t-432*t*t)*1.125);pic(p,"platform",QRect(148,320,64,17));pic(p,"player",QRect(156,271-rise,49,49));label(p,"loading",180,480);return;}
 if(page==Diagnostic){p.setPen(Qt::black);QRect area(10,12,340,410);QFont f("Sans Serif");for(int px=16;px>=8;--px){f.setPixelSize(px);p.setFont(f);if(p.fontMetrics().boundingRect(area,Qt::AlignLeft|Qt::AlignTop|Qt::TextWordWrap,diagnostic).height()<=area.height())break;}p.drawText(area,Qt::AlignLeft|Qt::AlignTop|Qt::TextWordWrap,diagnostic);QRect fr(15,425,160,48),ar(185,425,160,48);pic(p,pressedAction==CycleFrame?"pressed":"button",fr);plain(p,"Frame mode",fr,15);hits.append(qMakePair(fr,int(CycleFrame)));pic(p,pressedAction==CycleAudio?"pressed":"button",ar);plain(p,"Audio mode",ar,15);hits.append(qMakePair(ar,int(CycleAudio)));QRect aw(75,478,210,45);pic(p,pressedAction==CycleAwake?"pressed":"button",aw);plain(p,"Awake mode",aw,15);hits.append(qMakePair(aw,int(CycleAwake)));button(p,"back",530,BackPause);button(p,"exit",585,Quit);return;}
 if(page==Tutorial){label(p,"tutorial_title",180,95);QFont f("Sans Serif");f.setPixelSize(19);p.setFont(f);p.setPen(Qt::black);QString msg=tutorialStep==0?"Guide Doodle the Doodler by tilting left and right.\nTouch the screen to shoot.":tutorialStep==1?"Jump on these platforms:":"Avoid monsters and black holes.";p.drawText(QRect(30,155,300,155),Qt::AlignCenter|Qt::TextWordWrap,msg);if(tutorialStep==0)pic(p,"player",QRect(145,325,65,65));if(tutorialStep==1)pic(p,"platform",QRect(136,325,86,22));if(tutorialStep==2){pic(p,"tutorial_monster",QRect(85,325,65,60));pic(p,"tutorial_hole",QRect(210,325,60,60));}plain(p,QString("%1 / 3").arg(tutorialStep+1),QRect(120,465,120,28));button(p,"ok",505,NextTutorial);return;}
 if(page==Over){drawOver(p,lastScore);return;}
 pic(p,"title",QRect(24,38,305,83));
 if(page==Main){double sec=elapsed.elapsed()/1000.0;int ux=18+int(12*std::sin(sec*1.6)),uy=106+int(9*std::sin(sec*2.2));QImage ufo=QImage();if(!cache.contains("menu_ufo"))cache.insert("menu_ufo",QImage(":/assets/sprite47.png"));ufo=cache.value("menu_ufo");if(!ufo.isNull())p.drawImage(QRect(ux,uy,82,82*ufo.height()/qMax(1,ufo.width())),ufo);pic(p,"bug1",QRect(18,15,30,24));pic(p,"bug2",QRect(300,140,26,36));pic(p,"bug3",QRect(28,470,38,27));pic(p,"bug4",QRect(260,310,38,27));pic(p,"bug5",QRect(294,500,40,28));button(p,"play",155,Play,135);button(p,"scores",225,ShowScores,155);button(p,"options",295,ShowOptions,140);button(p,"exit",365,Quit,165);pic(p,"platform",QRect(274,480,65,17));pic(p,"player",QRect(281,431-int(jumpRise()),49,49));for(int i=0;i<5;++i)pic(p,QString("tear%1").arg(i%3+1),QRect(i*76,565,76,76));return;}
 if(page==Paused){label(p,"paused",180,148);button(p,"resume",200,Resume);button(p,"menu",270,Home);if(debugMode)button(p,"diagnostics",340,ShowDiagnostics);button(p,"exit",debugMode?410:340,Quit);return;}
 if(page==Options){label(p,"options",180,148);button(p,sound?"sound_on":"sound_off",175,ToggleSound);button(p,QString("tilt%1").arg(gain),230,CycleGain);button(p,QString("aim%1").arg(aim),285,CycleAim);button(p,tutorial?"tutorial_on":"tutorial_off",340,ToggleTutorial);QRect dr(75,395,210,48);pic(p,pressedAction==ToggleDebug?"pressed":"button",dr);plain(p,debugMode?"Debug mode: ON":"Debug mode: OFF",dr,17);hits.append(qMakePair(dr,int(ToggleDebug)));button(p,"name",450,EditName,180,210);plain(p,playerName,QRect(30,500,300,23),15);button(p,"reset",542,ResetOptions,100,160);button(p,"back",542,Home,270,150);return;}
 if(page==Scores){label(p,"scores",180,145);for(int i=0;i<10;++i){int y=175+i*34;if(i%2==0)p.fillRect(QRect(18,y,324,32),QColor(190,170,120,35));plain(p,QString::number(i+1)+".",QRect(23,y,37,32),17);plain(p,i<scores.size()?scoreNames.value(i,"Player"):QString("-"),QRect(64,y,145,32),17,Qt::AlignVCenter|Qt::AlignLeft);if(i<scores.size())scoreDigits(p,scores[i],QRect(210,y,126,32));else plain(p,"-",QRect(210,y,126,32),18,Qt::AlignVCenter|Qt::AlignRight);}button(p,"back",550,Home);}
 }
 int hitAt(const QPoint& point)const{QPoint pt(int(point.x()*360.0/qMax(1,width())),int(point.y()*640.0/qMax(1,height())));for(int i=0;i<hits.size();++i)if(hits[i].first.contains(pt))return hits[i].second;return -1;}
 void mousePressEvent(QMouseEvent* e){pressedAction=hitAt(e->pos());update();e->accept();}
 void mouseReleaseEvent(QMouseEvent* e){int a=pressedAction;pressedAction=-1;update();e->accept();if(a>=0&&hitAt(e->pos())==a)emit action(a);}
};
#endif
