#import <Cocoa/Cocoa.h>
#include <unistd.h>
int main(int argc,char **argv){
    @autoreleasepool {
        NSString *root=[NSHomeDirectory() stringByAppendingPathComponent:@"Library/Application Support/Fahrschule Berlin"];
        NSString *bin=[[[NSBundle mainBundle] executablePath] stringByDeletingLastPathComponent];
        NSString *exe=[bin stringByAppendingPathComponent:@"RoR"];
        BOOL road=argc>1&&!strcmp(argv[1],"--autobahn");
        if(argc==1||(!road&&strcmp(argv[1],"--berlin"))){
            [NSApplication sharedApplication];
            [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
            [NSApp finishLaunching];
            [NSApp activateIgnoringOtherApps:YES];
            NSAlert *alert=[NSAlert new];
            alert.messageText=@"Fahrschule Berlin";
            alert.informativeText=@"Choose a route. Press M while driving to adjust traffic density and controls.";
            [alert addButtonWithTitle:@"Berlin"];
            [alert addButtonWithTitle:@"Autobahn"];
            [alert addButtonWithTitle:@"Cancel"];
            NSInteger result=[alert runModal];
            if(result==NSAlertThirdButtonReturn)return 0;
            road=result==NSAlertSecondButtonReturn;
        }
        setenv("HOME",root.fileSystemRepresentation,1);
        setenv("FAHRSCHULE","1",1);
        setenv(road?"SCHULE_AUTOBAHN":"SCHULE_CITY","1",1);
        setenv("SCHULE_SKY",[root stringByAppendingPathComponent:@"RigsOfRods/Kloofendal.jpg"].fileSystemRepresentation,1);
        chdir(bin.fileSystemRepresentation);
        execl(exe.fileSystemRepresentation,"RoR","-pos",road?"7850 2 4089.175":"780 2 190.2","-rot","180",
            "-map",road?"autobahn_a.terrn2":"berlin_training.terrn2","-truck","accord.truck","-enter",NULL);
        perror("Fahrschule");
        return 1;
    }
}
