    void sign(V foot,V direction,int tile,float height=2.45f,float width=.9f){
        auto r=direction.crossProduct(y);
        box(foot-x*.04f-z*.04f,.08f,height,.08f,glass);
        image(4,foot-direction*.09f+y*(height-width*.5f)-r*(width*.5f),r*width,y*width,
              (tile%4)*.25f,(tile/4)*.0625f,.25f,.0625f,C(1,1,1));
        image(4,foot-direction*.045f+y*(height-width*.5f)-r*(width*.5f),r*width,y*width,
              (tile%4)*.25f,.5f+(tile/4)*.0625f,.25f,.0625f,C(1,1,1));
    }
    void garage(){
        // Terrain supplies the floor. Retaining walls keep cars on the ramps.
        for(float side:{-1.f,1.f}){
            float edge=640+side*19;
            box({970,-3,edge},108,3.8,.4,kerb,true);
            box({970,.8f,edge},108,.13,.4,dark);
            sign({1024+side*55,0,640-side*5},x*(-side),15,2.4,1.3);
            for(int k=0;k<16;k++){
                V a(1004+k*2.5f,-2.962f,640+side*9);
                face(a,x*.09f,z*(side*5.2f),paint);
                if(k%3==0){
                    V c=a+x*1.25f+z*(side*2.6f);
                    car(c,z*(-side),k);
                    solid(c-x*.9f-z*2.1f,{1.8f,1.45f,4.2f});
                }
                if(k%4==0){
                    box(a-z*(side*1.8f),.46,2.75,.46,kerb,true);
                    box(a-z*(side*1.8f)+y, .48,.38,.48,C(1,.65,.04));
                    box(a-z*(side*4)+y*2.25f,3,.07,.28,paint);
                }
            }
        }
        // Stagger the short walls around the central spawn.
        for(int s:{-1,1}){
            float wall=1024+s*9.f;
            box({wall,-3,s<0?632.f:639.f},.5f,2.25f,9,kerb,true);
            for(int j=0;j<5;j++)box({wall-.02f,-2.8f+j*.39f,s<0?640.7f:638.97f},.54f,.18f,.35f,C(1,.66,.05));
        }
        box({1001,-.65f,621},46,.65,38,glass,true);
        face({1001,-.65f,621},x*46,z*38,C(.28,.29,.29));
        building({1002,0,622},44,36,3);
    }
    void transit(V a,V f,bool rail,bool braking,bool hazards){
        V r=f.crossProduct(y);
        float h=rail?7:4.5f;
        C yellow(.99,.69,.025);
        auto panel=[&](float start,float bottom,float width,float height,float length,C c){
            V o=a+f*start+y*bottom-r*(width*.5f);
            for(float side:{0.f,1.f}){
                face(o+r*(width*side),f*length,y*height,c*(side?.93f:.78f));
                face(o+f*(length*side),r*width,y*height,c);
            }
            face(o+y*height,r*width,f*length,c);
        };
        panel(-h,.18,2.44,.82,h*2,yellow);
        panel(-h,1,2.42,1.48,h*2,glass);
        panel(-h,2.48,2.44,.36,h*2,yellow);
        for(float i=-h+.2f;i<h;i+=1.55f)panel(i,1,2.45,1.48,.085,dark);
        for(float side:{-1.f,1.f}){
            for(float end:{-1.f,1.f}){
                V c=a+f*(end*(h+.025f))+r*(side*.91f)+y*.59f;
                face(c-r*.14f,r*.28f,y*.16f,hazards?C(1,.5,0):end>0?paint:C(braking?1:.53,0,0));
                if(!rail){
                    V hub=a+f*(end*(h-1.6f))+r*(side*1.26f)+y*.44f;
                    for(int i=0;i<16;i++){
                        auto spoke=[&](int n){return f*std::cos(n*.392699f)+y*std::sin(n*.392699f);};
                        auto k=mesh->getCurrentVertexCount();
                        V u=spoke(i),v=spoke(i+1);
                        for(V q:{hub,hub+u*.24f,hub+v*.24f,hub+u*.45f,hub+v*.45f}){
                            mesh->position(q);mesh->colour(q.distance(hub)>.25f?dark:kerb);
                        }
                        mesh->triangle(k,k+1,k+2);mesh->quad(k+1,k+2,k+4,k+3);
                    }
                }
            }
            face(a+r*1.24f+f*(side*(h-2)-.5f)+y*.25f,f,y*2.18f,dark);
        }
        // Roof display and body trim stand clear of the window faces.
        for(float end:{-1.f,1.f}){
            V head=a+f*(end*(h+.04f))+y*2.15f;
            face(head-r*.99f,r*1.98f,y*.29f,dark);
            for(int i=0;i<9;i++)
                face(head+r*(-.77f+i*.17f)+f*(end*.02f)+y*.08f,r*.12f,y*.09f,C(.98,.67,.24));
        }
        if(rail){
            panel(-3,2.84,1.7,.32,6,kerb);
            face(a+y*3.16f,f*.1f,y*1.45f+f*1.5f,dark);
            face(a+y*4.61f+f*1.5f,f*.1f,y*.89f-f*1.5f,dark);
        }
    }
    void cyclist(V a,V f,float phase){
        auto r=f.crossProduct(y);
        for(float s:{-1.f,1.f}){
            V c=a+f*(s*.56f)+y*.34f;
            for(int i=0;i<16;i++){
                auto spoke=[&](int n){return f*std::cos(n*.392699f)+y*std::sin(n*.392699f);};
                face(c+spoke(i)*.34f,(spoke(i+1)-spoke(i))*.34f,-spoke(i)*.05f,dark);
            }
            face(c,f*.055f,y*.55f-f*(s*.23f),glass);
            auto hip=a+r*(s*.14f)+y*.91f;
            face(hip-r*.055f,r*.11f,f*.16f-y*(.53f+s*.16f*std::sin(phase)),dark);
            face(hip+y*.48f,r*.09f,f*.49f-y*.39f,dark);
        }
        face(a-y*(-.5f)-f*.56f,f*1.12f,y*.075f,C(.85,.2,.04));
        box(a+V(-.17,.87,-.17),.34,.57,.34,C(.94,.49,.08));
        box(a+V(-.12,1.44,-.12),.24,.24,.24,C(.65,.43,.27));
        box(a+V(-.15,1.65,-.15),.3,.12,.3,paint);
    }
