const fs=require('fs'),path=require('path');
const sharp=require('C:/Program Files/WindowsApps/OpenAI.CodexPrimaryRuntime.v26-923-495-0_26.923.495.0_x64__3k8sg7r9htsxt/dependencies/node/node_modules/sharp');
const dir=__dirname, assets=path.join(dir,'assets'), out=path.join(dir,'rendered');fs.mkdirSync(out,{recursive:true});
function img(file,x,y,w,h,fit='none'){const mime=file.endsWith('.svg')?'image/svg+xml':'image/png';return `<image x="${x}" y="${y}" width="${w}" height="${h}" preserveAspectRatio="${fit}" href="data:${mime};base64,${fs.readFileSync(path.join(assets,file)).toString('base64')}"/>`;}
async function render(name,w,h,body){const svg=`<svg xmlns="http://www.w3.org/2000/svg" width="${w}" height="${h}" viewBox="0 0 ${w} ${h}">${body}</svg>`;fs.writeFileSync(path.join(out,name+'.svg'),svg);await sharp(Buffer.from(svg)).png().toFile(path.join(out,name+'.png'));}
(async()=>{
await render('TableBackground',3840,2160,`<rect width="3840" height="2160" fill="#1d1d1d"/>${img('f1534.svg',0,-2.42,3840,2169.645)}${img('0e164.svg',-1024.8,368.07,5888.4,4873.226)}${img('a5d56.svg',-574.8,409.24,4989.6,4129.832)}<g fill="none" stroke="#ffbc2d" stroke-width="2" stroke-dasharray="20 20"><rect x="1150" y="1182.19" width="240" height="344.532" rx="20"/><rect x="2450" y="1182.19" width="240" height="344.532" rx="20"/></g>`);
const faces=['56090.png','246c8.png','fc3ea.png','07f17.png','294b5.png'];const icons=['90541.svg','b4166.svg','33471.svg','4a764.svg','f900a.svg'];const colors=['#d37000','#c43838','#6f42d9','#2787e2','#6f42d9'];
for(let i=0;i<5;i++){
 const w=393.752,h=561.697;
 let body=`<defs><clipPath id="round"><rect width="${w}" height="${h}" rx="20"/></clipPath></defs><g clip-path="url(#round)">${img(faces[i],0,0,w,h,'xMidYMid slice')}<rect x="10" y="10" width="${w-20}" height="${h-20}" rx="10" fill="none" stroke="${colors[i]}" stroke-width="20"/>`;
 if(i===1||i===3){body+=`<path d="M0 393.066 H148.63 Q168.63 393.066 168.63 413.066 V561.697 H20 Q0 561.697 0 541.697Z" fill="${colors[i]}"/>`;body+=i===1?img('5acb0.svg',46.815,439.881,75,75):img('7e6b3.svg',49.315,442.381,74.03,70);}
 body+=img(icons[i],281.292,0,112.42,112.42)+'</g>';await render('TableCard_'+i,w,h,body);
}
for(const [name,file] of [['TableBulletDeck','46454.png'],['TableActionDeck','0ac02.png']])await render(name,240.585,343.693,`<defs><clipPath id="r"><rect width="240.585" height="343.693" rx="20"/></clipPath></defs><g clip-path="url(#r)">${img(file,0,0,240.585,343.693,'xMidYMid slice')}<rect x="2.5" y="2.5" width="235.585" height="338.693" rx="17.5" fill="none" stroke="#ffbc2d" stroke-width="5"/></g>`);
fs.copyFileSync(path.join(assets,'3c058.png'),path.join(out,'TableDie.png'));
console.log('Rendered background, five separate card faces, two decks and die.');
})();
