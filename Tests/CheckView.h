#import <WebKit/WebKit.h>
static WKWebView *findBrowser(NSView *root){
 if([root isKindOfClass:WKWebView.class]) return (WKWebView*)root;
 for(NSView *v in root.subviews){WKWebView *found=findBrowser(v);if(found)return found;}
 return nil;
}
static bool evaluate(WKWebView *web, NSString *code){
 __block bool done=false,passed=false;
 [web evaluateJavaScript:code completionHandler:^(id value,NSError *error){
    NSLog(@"J08a check %@ / %@",value,error);
    passed=!error&&[value isKindOfClass:NSString.class]&&[value hasPrefix:@"PASS"];
    done=true;
 }];
 for(int i=0;i<100&&!done;++i)pump(.05);
 return passed;
}
static void photograph(WKWebView *web,NSString *name){
 __block bool done=false;
 [web takeSnapshotWithConfiguration:nil completionHandler:^(NSImage *image,NSError *error){
   if(image){
    NSBitmapImageRep *bitmap=[NSBitmapImageRep imageRepWithData:image.TIFFRepresentation];
    NSData *png=[bitmap representationUsingType:NSBitmapImageFileTypePNG properties:@{}];
    [png writeToFile:[@"screens/" stringByAppendingString:name] atomically:YES];
   }else NSLog(@"Snapshot error %@",error);
   done=true;
 }];
 for(int i=0;i<60&&!done;++i)pump(.05);
}
// Allow the editor to publish its first native snapshot before the full check.
// Retry only pending startup, never a JS failure or a failed layout check.
static bool waitForSnapshot(WKWebView *web){
 NSDate *deadline=[NSDate dateWithTimeIntervalSinceNow:15];
 while([deadline timeIntervalSinceNow]>0){
  __block int result=0;
  [web evaluateJavaScript:@"(()=>{if(window.editorErrors?.length)return 'errors';const boot=document.getElementById('bootStatus');return boot&&boot.textContent==='Engine ready'&&typeof window.tgDispatch==='function'?'ready':'pending'})()"
      completionHandler:^(id value,NSError *error){
       if(error||![value isKindOfClass:NSString.class]||[value isEqualToString:@"errors"]){NSLog(@"Startup error %@ %@",value,error);result=-1;}
       else result=[value isEqualToString:@"ready"]?1:2;
      }];
  while(!result&&[deadline timeIntervalSinceNow]>0)pump(.05);
  if(result!=2)return result==1;
  pump(.15);
 }
 return false;
}
static bool checkView(NSView *root,int cycle){
 WKWebView *web=findBrowser(root);
 for(int i=0;i<30&&!web;++i){pump(.1);web=findBrowser(root);}
 if(!web){NSLog(@"No embedded WebKit view");return false;}
 NSString *probe=[NSString stringWithUTF8String:R"JS((()=>{
 const visible=e=>!!e&&e.getBoundingClientRect().height>1&&e.getBoundingClientRect().width>1;
 const tabs=[...document.querySelectorAll('#samTabs button')].filter(visible).map(x=>x.textContent);
 const info={errors:window.editorErrors,tabs,boot:document.getElementById('bootStatus')?.textContent};
 const good=tabs.join('|')==='Capture|Playback|Envelopes|Filters|Slice|Multisample|Modulation|FX' &&
 ['wave','fullExport','sliceExport'].every(id=>visible(document.getElementById(id))) &&
 !info.errors.length && typeof window.tgDispatch==='function' && info.boot!=='Starting engine…';
 return (good?'PASS ':'FAIL ')+JSON.stringify(info);
})())JS"];
 if(!waitForSnapshot(web)||!evaluate(web,probe)){photograph(web,@"startup-error.png");return false;}
 // The chord library joins the page when the plug-in serves it.
 if(!evaluate(web,@"(()=>{const n=CHORD13.readBank(document.getElementById('chordBank').textContent).length;return (n===500?'PASS ':'FAIL ')+n+' progressions'})()"))return false;
 if(cycle)return true;
 if(!evaluate(web,@"(()=>{const s=document.getElementById('skinSelect');if(s.value!=='ion'||S.skin!=='ion')return 'FAIL default';s.value='alloy';s.dispatchEvent(new Event('change',{bubbles:true}));return 'PASS default ION'})()"))return false;
 pump(.6);
 if(!evaluate(web,@"document.documentElement.dataset.skin==='alloy'&&document.querySelector('.presetPath').textContent.length?'PASS ALLOY and preset path':'FAIL preferences'"))return false;
 photograph(web,@"01-alloy.png");
 if(!evaluate(web,@"(()=>{const t=document.getElementById('presetTrigger'),p=document.getElementById('presetPanel'),old=activeTab;t.click();const r=p.getBoundingClientRect(),ok=r.width>0&&r.bottom<=innerHeight+1&&p.contains(document.elementFromPoint(r.left+25,r.top+26))&&activeTab===old&&!document.querySelector('[data-page=library]');return ok?'PASS preset menu':'FAIL preset menu '+JSON.stringify(r)})()"))return false;
 pump(.15);photograph(web,@"presets-alloy.png");
 if(!evaluate(web,@"(()=>{document.getElementById('presetTrigger').click();return document.getElementById('presetPanel').hidden?'PASS close':'FAIL close'})()"))return false;
 NSString *drop=[NSString stringWithUTF8String:R"JS((()=>{
 const bytes=new Uint8Array(44+48000),v=new DataView(bytes.buffer);
 for(const [offset,text] of [[0,'RIFF'],[8,'WAVEfmt '],[36,'data']]) for(let i=0;i<text.length;i++)bytes[offset+i]=text.charCodeAt(i);
 for(const [o,x] of [[4,bytes.length-8],[16,16],[24,48000],[28,96000],[40,48000]])v.setUint32(o,x,true);
 for(const [o,x] of [[20,1],[22,1],[32,2],[34,16]])v.setUint16(o,x,true);
 for(let i=0;i<24000;i++)v.setInt16(44+i*2,Math.sin(i*.05)*20000*Math.exp(-(i%4000)/950),true);
 window.testDrop07=target=>{
  const dt=new DataTransfer();dt.items.add(new File([bytes],'J07b-test.wav',{type:'audio/wav'}));
  const ev=new Event('drop',{bubbles:true,cancelable:true});Object.defineProperty(ev,'dataTransfer',{value:dt});
  target.dispatchEvent(ev);return ev.defaultPrevented;
 };
 return window.testDrop07(document.getElementById('wave'))?'PASS drop dispatched':'FAIL drop';
})())JS"];
 if(!evaluate(web,drop))return false;
 pump(1.5);
 if(!evaluate(web,@"(()=>{const d={ready:S.ready,rate:S.rate,duration:S.duration,errors:window.editorErrors,status:S.status};return (S.ready&&S.rate===48000&&Math.abs(S.duration-500)<.1?'PASS ':'FAIL ')+JSON.stringify(d)})()"))return false;
 if(!evaluate(web,@"(()=>{const s=document.getElementById('skinSelect');s.value='ion';s.dispatchEvent(new Event('change',{bubbles:true}));return 'PASS skin requested'})()"))return false;
 pump(.8);photograph(web,@"02-ion.png");
 if(!evaluate(web,@"(()=>{const t=document.getElementById('presetTrigger'),p=document.getElementById('presetPanel'),old=activeTab;t.click();const r=p.getBoundingClientRect(),ok=r.width>0&&r.bottom<=innerHeight+1&&p.contains(document.elementFromPoint(r.left+25,r.top+26))&&activeTab===old&&!document.querySelector('[data-page=library]');return ok?'PASS preset menu':'FAIL preset menu '+JSON.stringify(r)})()"))return false;
 pump(.15);photograph(web,@"presets-ion.png");
 if(!evaluate(web,@"(()=>{document.getElementById('presetTrigger').click();return document.getElementById('presetPanel').hidden?'PASS close':'FAIL close'})()"))return false;
 if(!evaluate(web,@"document.documentElement.dataset.skin==='ion'?'PASS ION':'FAIL skin'"))return false;
 for(NSString *tab in @[@"playback",@"edit",@"env",@"filter",@"slice",@"map",@"mod",@"fx",@"capture"]){
   NSString *code=[NSString stringWithFormat:@"(()=>{showTab('%@');return 'PASS '+activeTab})()",tab];
   if(!evaluate(web,code))return false;
   pump(.4);
   if([tab isEqualToString:@"slice"]){
    if(!evaluate(web,@"(()=>{const knob=document.querySelector('#senseDial [role=slider]');return knob?.offsetWidth&&markerLayout(document.getElementById('wave'),false,null).flags.length===0&&note8(60)==='C3'?'PASS slice controls':'FAIL slice controls'})()"))return false;
   }
   if([tab isEqualToString:@"map"]){
    if(!evaluate(web,@"window.testDrop07(document.querySelector('[data-pitch=\"48\"]'))?'PASS key drop':'FAIL key drop'"))return false;
    pump(1.2);
    if(!evaluate(web,@"S.zones.some(z=>z.ready&&z.root===48)?'PASS mapped WAV':'FAIL mapping '+S.status"))return false;
   }
   photograph(web,[tab stringByAppendingString:@".png"]);
   if(!evaluate(web,@"(()=>{const p=document.querySelector('.sam-page:not([hidden]) > :not([hidden])');return (p&&p.clientHeight>0&&!window.editorErrors.length?'PASS ':'FAIL ')+JSON.stringify({tab:activeTab,errors:window.editorErrors,height:p?.clientHeight,content:p?.scrollHeight})})()"))return false;
 }
 // J13: with an instrument loaded, Capture offers only the chord sampler, because everything else there would clear it.
 if(!evaluate(web,@"(()=>{groupChoice.capture=3;showTab('capture',false);return 'PASS open capture'})()"))return false;
 pump(.6);
 if(!evaluate(web,@"(()=>{const x=document.getElementById('chord13');return x.offsetWidth&&!document.getElementById('aTest').offsetWidth&&S.zones.length?'PASS chords beside the loaded bank':'FAIL chords beside a bank'})()"))return false;
 photograph(web,@"chords-beside-bank.png");
 if(!evaluate(web,@"(()=>{groupChoice.map=3;showTab('map',false);return document.getElementById('mapEdit8').offsetWidth?'PASS mapped controls':'FAIL region'})()"))return false;
 pump(.4);photograph(web,@"region-editor.png");
 if(!evaluate(web,@"(()=>{navigate8('slice');const b=[...document.querySelectorAll('dialog.modal8[open]:not(#liveRoutes10) button')].find(x=>x.textContent==='Cancel');if(!b||!b.offsetWidth)return 'FAIL no visible Cancel';b.click();return activeTab==='map'&&S.zones.length?'PASS protected map':'FAIL lost mapping'})()"))return false;
 if(!evaluate(web,@"(()=>{navigate8('slice');const b=[...document.querySelectorAll('dialog.modal8[open]:not(#liveRoutes10) button')].find(x=>x.textContent==='Discard & continue');if(!b||!b.offsetWidth)return 'FAIL no visible Discard';b.click();return 'PASS discard requested'})()"))return false;
 pump(.6);
 if(!evaluate(web,@"activeTab==='slice'&&!S.ready&&!S.file&&!S.duration&&!S.zones.length&&!bins.length&&document.getElementById('regWave8').hidden?'PASS empty slice':'FAIL stale waveform'"))return false;
 if(!evaluate(web,@"window.testDrop07(document.getElementById('wave'))?'PASS reload':'FAIL reload'"))return false;
 pump(1.2);
 if(!evaluate(web,@"(()=>{send('slicecreate','equal',4);return 'PASS create'})()"))return false;
 pump(.6);
 if(!evaluate(web,@"(()=>{if(S.slices.length!==4)return 'FAIL slices';navigate8('map');const b=[...document.querySelectorAll('dialog.modal8[open]:not(#liveRoutes10) button')].find(x=>x.textContent==='Discard & continue');if(!b||!b.offsetWidth)return 'FAIL no visible Discard';b.click();return 'PASS discard requested'})()"))return false;
 pump(.6);
 if(!evaluate(web,@"activeTab==='map'&&!S.ready&&!S.file&&!S.duration&&!S.slices.length&&!bins.length&&document.getElementById('regWave8').hidden?'PASS empty map':'FAIL stale slice audio'"))return false;
 photograph(web,@"empty-after-discard.png");
 // Leave the instrument the way a user does. The Notes sampler and its hardware and Live controls are then all there, as in J12d.
 if(!evaluate(web,@"(()=>{navigate8('capture');const b=[...document.querySelectorAll('dialog.modal8[open]:not(#liveRoutes10) button')].find(x=>x.textContent==='Discard & continue');if(!b||!b.offsetWidth)return 'FAIL no visible Discard';b.click();return 'PASS leave the instrument'})()"))return false;
 if(!evaluate(web,@"(()=>{groupChoice.capture=3;showTab('capture',false);return 'PASS Multi Sample page'})()"))return false;
 pump(.8);
 if(!evaluate(web,@"(()=>{const b=document.querySelector('#c13mode [data-mode=notes]');if(!b.offsetWidth)return 'FAIL no Notes switch';b.click();return 'PASS choose Notes'})()"))return false;
 pump(.6);
 if(!evaluate(web,@"(()=>{groupChoice.capture=3;showTab('capture',false);return document.getElementById('aTest').offsetWidth?'PASS hardware controls':'FAIL Auto Sampler'})()"))return false;
 pump(.4);photograph(web,@"auto-sampler.png");
 if(!evaluate(web,@"(()=>{const r=document.querySelector('#auto8 .route11'),s=r.querySelector('select');s.value='1';s.onchange();return r.querySelectorAll('select').length===4&&r.querySelectorAll('select')[1].offsetWidth>0&&document.getElementById('aPort').offsetWidth===0?'PASS inline Live source':'FAIL source selector'})()"))return false;
 pump(.3);photograph(web,@"live-source.png");
 if(!evaluate(web,@"(()=>{const s=document.querySelector('#auto8 .route11 select');s.value='0';s.onchange();return document.getElementById('aPort').offsetWidth?'PASS hardware restored':'FAIL hardware restored'})()"))return false;
 printf("J08 WebKit tabs, skins, native waveform and keyboard WAV drops passed\n");
 return true;
}
