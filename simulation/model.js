// Orthographic triangle rasterizer. Coordinates in mm, Z toward the lens.
const canvas=$('scene'), ctx=canvas.getContext('2d'), tau=Math.PI*2;
let covered=true,yaw=1.02,pitch=.24,zoom=1,split=0,levels=[0,0,0],pending=false;
function redraw(){
    if(!pending) requestAnimationFrame(()=>{pending=false;render()});
    pending=true;
}
function render(){
    const ratio=Math.min(2,devicePixelRatio+0.5,1500/canvas.clientWidth);
    const w=canvas.width=Math.round(canvas.clientWidth*ratio);
    const h=canvas.height=Math.round(canvas.clientHeight*ratio);
    if(!w||!h)return;
    const img=ctx.createImageData(w,h), pixels=new Uint32Array(img.data.buffer);
    const depth=new Float32Array(w*h).fill(-1e5);
    const scale=Math.min(w/(173+split*120),h/(148+split*24))*zoom;
    const cy=Math.cos(yaw),sy=Math.sin(yaw),cp=Math.cos(pitch),sp=Math.sin(pitch);
    let lights=[];
    let axis=0;
    function project(x,y,z){
        if(axis===1)[x,y,z]=[z,y,x];
        if(axis===2)[x,y,z]=[x,z,y];
        y+=6;
        z+=split?5:3;
        const q=z*cy-x*sy;
        return [w/2+scale*(x*cy+z*sy),h/2+scale*(sp*q-cp*y),q*cp+sp*y];
    }
    function triangle(a,b,c,color,shine=0){
        const dx=b[0]-a[0],dy=b[1]-a[1],dz=(b[2]-a[2])*scale;
        const ex=c[0]-a[0],ey=c[1]-a[1],ez=(c[2]-a[2])*scale;
        const det=dx*ey-dy*ex;
        if(Math.abs(det)<.00001)return;
        const nx=(dy*ez-dz*ey)/det,ny=(dz*ex-dx*ez)/det;
        const len=Math.sqrt(nx*nx+ny*ny+1);
        const diff=Math.max(0,(-.42*nx-.78*ny+.46)/len);
        const spec=Math.pow(Math.max(0,(-.27*nx-.42*ny+.866)/len),22)*70;
        const k=.48+.78*diff+.22*Math.pow(1-1/len,3)+shine;
        const channel=v=>Math.min(255,(v&255)*k+spec)|0;
        const rgba=0xff000000|channel(color>>16)|(channel(color>>8)<<8)|(channel(color)<<16);
        const lo=Math.max(0,Math.ceil(Math.min(a[0],b[0],c[0]))),hi=Math.min(w-1,Math.max(a[0],b[0],c[0]));
        const top=Math.max(0,Math.ceil(Math.min(a[1],b[1],c[1]))),bottom=Math.min(h-1,Math.max(a[1],b[1],c[1]));
        for(let y=top;y<=bottom;y++){
            let u=((lo-a[0])*ey-(y-a[1])*ex)/det,v=((y-a[1])*dx-(lo-a[0])*dy)/det;
            for(let x=lo,i=y*w+x;x<=hi;x++,i++,u+=ey/det,v-=dy/det){
                if(u<0||v<0||u+v>1)continue;
                const z=a[2]+(u*dz+v*ez)/scale;
                if(z>=depth[i]){depth[i]=z;pixels[i]=rgba}
            }
        }
    }
    function quad(a,b,c,d,col,s){triangle(a,b,c,col,s);triangle(a,c,d,col,s)}
    function box(x,y,z,width,height,length,col,bevel=0){
        let prev;
        const a=width/2,b=height/2,r=Math.min(bevel,a,b,length/2);
        for(let [zz,inset] of [[-length/2,r],[-length/2+r,0],[length/2-r,0],[length/2,r]]){
            const u=a-inset,v=b-inset,t=Math.min(u,v,r*.7);
            const ring=[[-u+t,v],[u-t,v],[u,v-t],[u,-v+t],[u-t,-v],[-u+t,-v],[-u,-v+t],[-u,v-t]].map(([i,j])=>project(x+i,y+j,z+zz));
            for(let i=0;i<8;i++){
                let j=(i+1)%8;
                if(prev)quad(prev[i],prev[j],ring[j],ring[i],col);
                if(Math.abs(zz)==length/2)triangle(project(x,y,z+zz),ring[i],ring[j],col);
            }
            prev=ring;
        }
    }
    function lathe(x,y,z,profile,n=56){
        let prev;
        for(let [r,d,col,s] of profile){
            let ring=[];
            for(let i=0;i<n;i++) ring.push(project(x+r*Math.cos(i*tau/n),y+r*Math.sin(i*tau/n),z+d));
            if(prev)for(let i=0;i<n;i++){
                const j=(i+1)%n;
                quad(prev[i],prev[j],ring[j],ring[i],col,s);
            }
            prev=ring;
        }
    }
    function tube(x,y,z,r,l,col,n=40){
        lathe(x,y,z,[[0,0],[r,0,col],[r,l,col],[0,l,col]],n);
    }
    const steel=0xb3c3cb,ink=0x19242e,grey=0x435160,mint=0x41cfb0,board=0x12655d;
    const rear=-51-48*split, front=47+32*split;
    const black=0x282629,edge=0x383639,trim=0x181719,gold=0xc49a50;
    // Circular or rounded-square cross sections joined along the local axis.
    function shell(z,profile,x=0,y=0){
        let prev;
        for(const [r,corner,d,color] of profile){
            const ring=[];
            for(let i=0;i<96;i++){
                const angle=i*tau/96;
                const u=Math.cos(angle),v=Math.sin(angle);
                const a=Math.max(Math.abs(u),Math.abs(v)),b=Math.min(Math.abs(u),Math.abs(v));
                const t=r-corner;
                const k=b*r/a<=t?r/a:t*(a+b)+Math.sqrt(Math.max(0,corner*corner-t*t*(a-b)*(a-b)));
                ring.push(project(x+k*u,y+k*v,z+d));
            }
            if(prev)for(let i=0;i<96;i++){
                let j=(i+1)%96;
                quad(prev[i],prev[j],ring[j],ring[i],color);
            }
            prev=ring;
        }
    }
    // Silver rio body with side markings and a squared rear connector cover.
    box(0,0,0,44,34,73,0xd9d6ce,1);
    box(0,0,-35,45,35,3.2,trim,.65);
    box(0,0,rear,46,36,29,black,1.3);
    box(0,0,rear-13,46.4,36.4,2.4,trim,.5);
    for(let x of [-11,11]){
        tube(x,0,rear-20,7.6,6,steel);
        tube(x,0,rear-22,6.4,2,trim);
        for(let i=0;i<8;i++)tube(x+3.8*Math.cos(tau*i/8),3.8*Math.sin(tau*i/8),rear-22.4,.55,1,gold,8);
    }
    const lettering=['111 11110 01111 10001 10001 11111','010 10001 10000 11001 01010 00100','010 10001 01110 10101 00100 00100','010 10001 00001 10011 01010 00100','111 11110 11110 10001 10001 00100'];
    for(let side of [-1,1]){
        lettering.forEach((line,j)=>[...line].forEach((bit,i)=>{
            if(bit==='1')box(side*22.04,1.5-j*.68,-side*(i-16)*.68,.12,.7,.7,trim);
        }));
    }
    axis=2;
    for(let x of [-17,17])for(let z of [-29,18,rear-9,rear+9]){
        let h=z<-36?18.1:17.05;
        tube(x,z,h,1.65,.14,grey,20);tube(x,z,h+.14,.84,.1,trim,6);
    }
    // Tabletop pivot base and transverse locking screws.
    shell(-55,[[0,0,0],[28,10,0,trim],[30,12,2,black],[30,12,12,black],[28,10,14,edge],[0,0,14,black]],0,4);
    tube(0,4,-41,19,3,trim);
    for(let x of [-21,21])for(let z of [-16,24]){
        tube(x,z,-41,4,.34,trim,24);tube(x,z,-40.66,2.7,.22,steel,20);tube(x,z,-40.44,1.45,.1,trim,6);
    }
    axis=0;
    box(0,-29,0,37,23,37,black,3);
    for(let side of [-1,1]){
        box(side*21,-23,0,6,20,32,black,1.5);
        axis=1;
        tube(0,-27,side<0?-24.2:18,13,6.2,black);
        tube(0,-27,side<0?-25:24.2,8,.8,trim);
        tube(0,-27,side<0?-27:25,6.9,2,gold);
        tube(0,-27,side<0?-27.2:27,3,.2,0x6c502a,6);
        tube(4,-48,side<0?-30.3:30,5,.3,grey);
        tube(4,-48,side<0?-30.5:30.3,4,.2,trim);
        axis=0;
    }
    axis=0;
    if(split){
        const z=-37-19*split;
        box(0,0,z,42,32,1.6,board);
        box(0,0,z+2.5,21,8,3,ink,.7);
        for(let i=-7;i<=7;i+=2)for(let y of [-5,5])box(i*1.27,y,z+1.2,1,2.6,1,steel);
        for(let x of [-15,15])tube(x,0,z,3.2,7,grey);
        for(let x=-15;x<=15;x+=5)box(x,10,z+1,3,3,2,0xd5a35f);
    }
    if(split){
        tube(0,0,36.5,13,1.4,steel);
        tube(0,0,37.9,11,1.1,ink);
        tube(0,0,39,7,.5,0x133745);
        box(0,0,39.65,7.4,5,.2,0x397584);
    }
    // Recessed front plate, optical barrel, knurled focus ring
    const closed=covered&&!split;
    if(covered){
        const z=front+split*43;
        shell(z,[[24,24,-23],[36,10,-23,black],[39,13,-22,edge],[41,15,-19,black],
            [41,15,10,black],[40.6,14.6,12,black],[39.5,13.5,13.7,edge],[38,12,14.3,edge],
            [33.8,33.8,14.3,black],[33,33,13.5,trim],[33,33,10,trim],[34,34,8,edge],
            [35,35,7,trim],[35,35,-15,trim],[24,24,-23,black]]);
        for(let x of [-30,30])for(let y of [-30,30]){
            tube(x,y,z+14.32,2.45,.08,trim,24);
            tube(x,y,z+14.4,1.48,.08,0x484346,20);
            tube(x,y,z+14.48,.89,.08,0x100e12,6);
        }
    }
    shell(front,[[0,0,-10],[34,10,-10,trim],[36,12,-8,black],[36,12,1,black],[35,11,2,edge],[0,0,2,closed?0x26212b:0x154744]]);
    if(!closed)for(let x of [-31,31])for(let y of [-31,31]){
        tube(x,y,front+2,1.55,1,steel,20);
        tube(x,y,front+3,.9,.08,ink,6);
    }
    lathe(0,0,front,[[0,2],[26,2,ink],[26,3,grey],[24,4,steel],[15,4,ink],[15,7,grey],[13,8,steel],[13,11,ink],[12,12,grey],[10,12,ink],[9,11,steel],[8,10,0x111f36],[6,11,0x225477],[4,11.6,0x122d4d],[0,12,0x070e1e]],80);
    for(let i=0;i<56;i++)tube(13*Math.cos(i*tau/56),13*Math.sin(i*tau/56),front+7.5,.47,3.5,grey,6);
    tube(-3,3,front+12,1.1,.04,0x8acbef,16);
    tube(-4.7,1,front+12,.45,.04,steel,12);
    function lamp(x,y,z,r,group){
        const value=levels[group]/100,red=group===0;
        tube(x,y,z,r*1.23,.6,0xbb9142,16);
        const glass=red?0xbc1a2a:0x7896aa;
        lathe(x,y,z,[[0,.6],[r,.6,ink],[r,1.6,glass,value],[.84*r,2.2,glass,value],[.55*r,2.65,red?0xf34039:0xa6bfce,value*.65],[0,2.8,red?0xfd6354:steel,value*1.8]],16);
        if(value)lights.push([...project(x,y,z+2.8),r,value,red]);
    }
    layout.forEach(([x,y],i)=>lamp(x,y,front+2.1,2.5,i<24?2:1));
    for(let i=0;i<32;i++)lamp(20*Math.cos(i*tau/32),20*Math.sin(i*tau/32),front+4,1.32,0);
    if(closed){
        const red=levels[0]/100;
        lathe(0,0,front,[[16,6],[16,7,0x752227,red],[17,8,0xa52b32,red],[21,8,0xad2836,red],[22,7,0x762128,red],[22,6,0x512026]],80);
        lights=lights.filter(l=>!l[5]);
        if(red)for(let i=0;i<72;i++)lights.push([...project(19*Math.cos(i*tau/72),19*Math.sin(i*tau/72),front+8.1),2.35,red*.62,true]);
    }
    ctx.putImageData(img,0,0);
    ctx.globalCompositeOperation='lighter';
    for(let [x,y,z,r,v,red] of lights){
        if(cy*cp<.03||depth[Math.round(y)*w+Math.round(x)]>z+1)continue;
        let radius=scale*r*3.7;
        let g=ctx.createRadialGradient(x,y,0,x,y,radius);
        const c=red?'255,28,18':'188,227,255';
        g.addColorStop(0,'rgba(255,255,255,'+v+')');
        for(let [f,a] of [[.13,.76],[.26,.33],[.5,.09],[1,0]])g.addColorStop(f,'rgba('+c+','+a*v+')');
        ctx.fillStyle=g;ctx.fillRect(x-radius,y-radius,2*radius,2*radius);
    }
    ctx.globalCompositeOperation='source-over';
}
let last;
canvas.onpointerdown=e=>{canvas.setPointerCapture(e.pointerId);last=[e.clientX,e.clientY]};
canvas.onpointermove=e=>{
    if(!last)return;
    yaw+=(e.clientX-last[0])*.009;
    pitch=Math.max(-1.5,Math.min(1.5,pitch+(e.clientY-last[1])*.009));
    last=[e.clientX,e.clientY];redraw();
};
canvas.onlostpointercapture=()=>last=null;
canvas.onwheel=e=>{e.preventDefault();zoom=Math.min(2.5,Math.max(.5,zoom*Math.exp(-e.deltaY*.001)));redraw()};
new ResizeObserver(redraw).observe(canvas);
