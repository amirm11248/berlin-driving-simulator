    // Keep through traffic on the current street and the next few crossings.
    // Recycle at the edge of the local area, never beside the driver.
    int active=0,serial=0;
    void populate(V player,V heading){
        const int target[]={14,30,48};
        int limit=target[trafficDensity()];
        bool vertical=std::abs(heading.z)>std::abs(heading.x);
        for(int i=0;i<count;i++){
            Driver& old=cars[i];
            if(i<active && old.local && old.pos.squaredDistance(player)<285*285 &&
               (i<limit||old.pos.squaredDistance(player)<95*95))continue;
            if(i>=limit){
                old=Driver{};old.pos={-5000,0,-5000};old.f=V::UNIT_X;continue;
            }
            for(int attempt=0;attempt<96;attempt++){
                unsigned k=++serial*2654435761u;
                bool cross=(i%5>=2&&i!=2&&i!=4)^(attempt>50);
                bool axisZ=vertical!=cross;
                float base=axisZ?player.z:player.x;
                int street=std::lround(((axisZ?player.x:player.z)-64)/128);
                if(cross||attempt>24)street+=int((k>>16)%3)-1;
                if(street<0||street>9)continue;
                float s=64+128*street;
                float along=base+int((k>>8)%461)-230;
                if(i<6&&!active&&!cross&&attempt==0)along=base+(i==2?-32:i==4?23:i==1?-189:103);
                if(along<84||along>1196||std::abs(std::remainder(along-64,128.f))<19)continue;
                Driver c{};
                c.local=true;
                c.west=74;c.east=1206;c.north=74;c.south=1206;
                float arc=(i%2?8.2f:11.8f)*1.5707963f;
                if(axisZ){
                    if(street<9){c.west=s+10;c.distance=c.east-c.west+arc+along-74;}
                    else c.distance=3*(1132+arc)+1206-along;
                }else if(street<9){c.north=s+10;c.distance=1206-along;}
                else c.distance=2*(1132+arc)+along-74;
                c.locate(i);
                if(!active&&!cross&&i%2&&std::abs(s-(axisZ?player.x:player.z))<5&&
                   (c.pos-player).dotProduct(heading)>-50&&(c.pos-player).dotProduct(heading)<125)continue;
                float dist=c.pos.distance(player);
                if(dist>256||dist<(active>i?166:16))continue;
                bool clear=true;
                for(int j=0;j<std::max(i,active);j++)if(i!=j){
                    V delta=cars[j].pos-c.pos;
                    if(std::abs(delta.dotProduct(c.f.crossProduct(V::UNIT_Y)))<2.8f&&
                       std::abs(delta.dotProduct(c.f))<c.half(i)+cars[j].half(j)+10)clear=false;
                }
                if(!clear)continue;
                c.speed=std::min(5.f,(dist-10)*.24f);
                old=c;break;
            }
            if(!old.local){old.pos={-5000,0,-5000};old.f=V::UNIT_X;}
        }
        active=limit;
        for(int i=limit;i<count;i++)if(cars[i].local)active=i+1;
    }
