const live=location.protocol==='http:', hex=n=>'0x'+n.toString(16).toUpperCase().padStart(2,'0');
$('mode').textContent=live?'●  Local C++':'●  Offline replay';
let version=2,mask=0,latched=0,token=0,timer,walking=false,settings=[1000,80,0,0];
const buttons=['red','corner','ring'];
function error(e){$('error').textContent=e?String(e):''}
async function call(input){
    const res=await fetch('/simulate',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(input)});
    if(!res.ok)throw Error(await res.text());
    return res.json();
}
function plot(title,time,caption,stats,rows){
    $('signal').textContent=title;$('time').textContent=time;$('caption').textContent=caption;
    $('stats').innerHTML=stats.map(([k,v])=>'<div><small>'+k+'</small><b>'+v+'</b></div>').join('');
    let svg='';
    rows.forEach(([label,values],i)=>{
        const y=9+43*i;
        svg+='<text x="0" y="'+(y+17)+'" font-family="Consolas" font-size="14" fill="#526673">'+label+'</text>';
        let path='';
        values.forEach(([fraction,on],j)=>{
            let x=63+655*fraction,h=y+(on?0:23);
            path+=j?'H'+x+'V'+h:'M'+x+' '+h;
        });
        svg+='<path d="M63 '+(y+23)+'H718" stroke="#d7e0e5"/><path d="'+path+'H718" fill="none" stroke="'+(i?'#4766ae':'#008972')+'" stroke-width="2.3"/>';
    });
    $('scope').innerHTML=svg;
}
function cancel(){
    clearTimeout(timer);walking=false;$('full').textContent='Full bring-up test · 7 patterns';$('walk').textContent='▶  Walking test';
}
async function write(n,auto=false){
    if(!auto)cancel();
    const serial=++token;
    mask=n;error('');
    try{
        const [address,data,clock,sda]=live?await call({mask:n}):frames[n];
        if(token!==serial)return false;
        const ok=$('fault').value==='ok';
        if(ok)latched=(~data&255)>>5;
        levels=buttons.map((id,i)=>{
            const bit=4>>i,requested=!!(n&bit);
            $(id).classList.toggle('on',requested);
            $(id).setAttribute('aria-pressed',requested);
            $(id).querySelector('code').textContent='P'+(7-i)+' · '+(requested?'ON':'OFF');
            return latched&bit?100:0;
        });
        $('note').className=ok?'':'bad';
        $('note').textContent=ok?'The model follows decoded writes. The driver cannot read acknowledgements.':'Write ignored. Buttons show requests. The powered receiver holds its previous state, even after All off. Reconnect to resend.';
        const trace=s=>Array.from(s,(c,i)=>[i/s.length,+c]);
        plot('I²C transmitter','1 ms / phase · '+clock.length+' ms','Pin 7 = SCL · Pin 8 = SDA · Both ACK slots show released SDA. Timing uses a virtual clock.',
            [['Write address',hex(address)],['Data byte',hex(data)],['Requested P7–P5',(data>>5).toString(2).padStart(3,'0')],['Latched byte',hex(255-(latched<<5))]],
            [['SCL',trace(clock)],['SDA',trace(sda)]]);
        redraw();return true;
    }catch(e){error(e);cancel();return false}
}
buttons.forEach((id,i)=>$(id).onclick=()=>write(mask^(4>>i)));
$('off').onclick=()=>write(0);$('all').onclick=()=>write(7);
$('fault').onchange=()=>write(mask);
$('walk').onclick=()=>sequence(false);
$('full').onclick=()=>sequence(true);
async function sequence(full){
    if(walking)return write(0);
    walking=true;$('walk').textContent='■  Stop';
    const steps=full?[4,2,1,6,5,3,7,0]:[4,2,1,0];
    if(full)$('full').textContent='Stop bring-up test';
    async function next(){
        const step=steps.shift();
        if(!await write(step,true)||!walking)return;
        if(full && step)$('full').textContent='Stop bring-up test · '+(8-steps.length)+' / 7';
        if(steps.length)timer=setTimeout(next,full?1500:1000);else cancel();
    }
    next();
};
const sliders=['Frequency','Duty limit','OUT 1 · Red','OUT 2 · White'];
$('sliders').innerHTML=sliders.map((name,i)=>'<label class="spread" for="s'+i+'">'+name+'<output id="o'+i+'"></output></label><input type="range" id="s'+i+'" min="'+(i?0:100)+'" max="'+(i?100:2000)+'">').join('');
function format(v){
    return '[pwm]\nfrequency_hz = '+v[0]+'\nmax_duty_percent = '+v[1]+'\n[output1]\nintensity_percent = '+v[2]+'\n[output2]\nintensity_percent = '+v[3];
}
function sync(v){
    v.forEach((x,i)=>{$('s'+i).value=x;$('o'+i).textContent=x+(i?'%':' Hz')});
}
function preview(v){
    let [f,cap,a,b]=v,period=Math.floor(1e6/f);
    const channel=x=>[x,Math.min(x,cap),Math.floor(period*Math.min(x,cap)/100)];
    return [f,cap,...channel(a),...channel(b)];
}
// At 1,000x slowdown, one real millisecond advances one simulated microsecond.
const windowUs=10000;
let slow=false, paused=false, elapsed=0, lastTime=0, animation=0;
let target={period:1000,t1:0,t2:0,d1:0,d2:0};
function displayPulse(){
    const {period,t1,t2,d1,d2}=target;
    const phase=elapsed%period;
    const red=slow?+(phase<t1)*100:d1;
    const white=slow?+(phase<t2)*100:d2;
    if(levels[0]!==red || levels[1]!==white || levels[2]!==white){
        levels=[red,white,white];
        redraw();
    }
    if(!slow)return;
    $('phase').value=Math.floor(elapsed);
    $('pulse').textContent=(elapsed/1000).toFixed(3)+' ms · Red '+(red?'ON':'OFF')+' · White '+(white?'ON':'OFF');
    $('cursor').setAttribute('transform','translate('+(63+655*elapsed/windowUs)+' 0)');
}
function advance(now){
    elapsed+=Math.max(0,now-lastTime);
    lastTime=now;
    if(elapsed>=windowUs)elapsed%=target.period;
    displayPulse();
    animation=requestAnimationFrame(advance);
}
function playback(enable,hold=false){
    cancelAnimationFrame(animation);
    if(!slow || !enable)elapsed=0;
    slow=enable;
    paused=hold;
    $('slow').setAttribute('aria-pressed',slow);
    $('slow').textContent=slow?'Exit slow motion':'Slow motion · 1,000×';
    $('pause').hidden=$('timeline').hidden=!slow;
    $('pause').textContent=paused?'Resume':'Pause';
    $('cursor').style.display=slow?'':'none';
    displayPulse();
    if(slow&&!paused){
        lastTime=performance.now();
        animation=requestAnimationFrame(advance);
    }
}
$('slow').onclick=()=>playback(!slow);
$('pause').onclick=()=>playback(true,!paused);
$('phase').oninput=()=>{elapsed=+$('phase').value;playback(true,true)};
function waveform(period,on){
    if(on===0 || on===period)return [[0,on>0]];
    const points=[];
    for(let start=0;start<windowUs;start+=period){
        points.push([start/windowUs,true]);
        if(start+on<windowUs)points.push([(start+on)/windowUs,false]);
    }
    return points;
}
function show(r,dragging=false){
    const [f,cap,a,d1,t1,b,d2,t2,m1,m2]=r;
    const values=[f,cap,a,b];
    if(!dragging)settings=values;
    sync(values);
    const period=Math.floor(1e6/f);
    target={period,t1,t2,d1,d2};
    const limited=[a>cap?'red':'',b>cap?'white':''].filter(Boolean);
    $('limitInfo').textContent=limited.length?'Duty limit caps '+limited.join(' and ')+' at '+cap+'%.':'Duty limit caps each output only above '+cap+'%.';
    plot('Target PWM','10 ms view · '+period+' µs / cycle',
        !d1&&!d2?'Both outputs are off. Run the sample INI or raise an output and the duty limit.':
        'High = LED on. Frequency sets cycles per second. Duty sets the fraction of each cycle spent on.',
        [['OUT 1 duty',d1+'%'],['OUT 2 duty',d2+'%'],['Red on-time',t1+' µs'],['White on-time',t2+' µs']],
        [['OUT 1',waveform(period,t1)],['OUT 2',waveform(period,t2)]]);
    $('scope').insertAdjacentHTML('beforeend','<path id="cursor" d="M0 1V85" stroke="#db572a" stroke-width="2" style="display:none"/>');
    if(slow)$('cursor').style.display='';
    displayPulse();
    $('measurement').textContent=live&&m1!=null?'Windows sample (300 ms): '+m1.toFixed(1)+'% / '+m2.toFixed(1)+'%. OS scheduling can distort timing.':live?'Move a slider or run the sample to measure Windows timing.':'Offline target preview. Start.cmd enables live C++ and INI import.';
}
async function apply(text,v){
    const id=++token;error('');
    if(!live){show(v?preview(v):sample);return}
    $('measurement').textContent='Sampling C++ outputs…';
    try{
        const r=await call({ini:text,previous:settings});
        if(id===token)show(r);
    }catch(e){if(id===token){show(preview(settings));error(e);$('measurement').textContent='Last applied state retained.'}}
}
sliders.forEach((_,i)=>{
    const get=()=>sliders.map((_,j)=>+$('s'+j).value);
    $('s'+i).oninput=()=>{
        token++;
        error('');
        show(preview(get()),true);
        if(live)$('measurement').textContent='Live target preview. Release to measure Windows timing.';
    };
    $('s'+i).onchange=()=>{let v=get();$('config').value=format(v);apply(format(v),v)};
});
$('config').value=ini;$('editor').hidden=!live;
$('file').onchange=async()=>{if($('file').files[0])$('config').value=await $('file').files[0].text()};
$('apply').onclick=()=>apply($('config').value);
$('example').onclick=()=>{ $('config').value=ini;apply(ini) };
$('stop').onclick=()=>{const v=[settings[0],settings[1],0,0];$('config').value=format(v);apply(format(v),v)};
function switchTo(n){
    if(version===n)return;
    $('config').value=ini;
    if(version===1)playback(false);
    version=n;cancel();token++;error('');
    $('v1').classList.toggle('active',n===1);$('v2').classList.toggle('active',n===2);
    $('serial').hidden=n===1;$('pwm').hidden=n===2;
    latched=0;$('fault').value='ok';levels=[0,0,0];redraw();
    if(n===2)write(0);else show(preview([1000,80,0,0]));
}
$('v1').onclick=()=>switchTo(1);$('v2').onclick=()=>switchTo(2);
$('face').onclick=()=>{yaw=pitch=0;zoom=1;split=0;update()};
$('iso').onclick=()=>{yaw=1.02;pitch=.24;zoom=1;split=0;update()};
$('explode').onclick=()=>{split=1-split;yaw=split?1.08:1.02;pitch=.24;zoom=1;update()};
$('cover').onclick=()=>{covered=!covered;update()};
function update(){
    $('cover').textContent=covered?'Remove cover':'Fit cover';
    $('hint').textContent=covered&&!split?'Cover hides X LEDs':'All groups exposed';
    $('explode').classList.toggle('active',!!split);
    $('legend').textContent=split?'Rear cover  /  PCB  /  Rio  /  LED plate':'Drag to orbit · Scroll to zoom';redraw();
}
$('save').onclick=()=>{
    const out=document.createElement('canvas');out.width=canvas.width;out.height=canvas.height;
    const c=out.getContext('2d');c.fillStyle='#203242';c.fillRect(0,0,out.width,out.height);c.drawImage(canvas,0,0);
    const link=document.createElement('a');link.href=out.toDataURL();link.download='Selfie-Aligner-V'+version+'.png';link.click();
};
write(0);
