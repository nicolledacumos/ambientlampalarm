#pragma once
#include <Arduino.h>

static const char kPage[] PROGMEM = R"HTML(<!doctype html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>Lamp</title>
<style>
body{margin:0 auto;max-width:26rem;padding:1.25rem;background:#1b1512;color:#f3e6d8;font:17px/1.45 system-ui,sans-serif}
h1{font-size:1.3rem;margin:0 0 .25rem}h2{font-size:1rem;margin:1.75rem 0 .5rem;color:#e8a860}
p{margin:.25rem 0;color:#cdb9a6}label{display:flex;justify-content:space-between;align-items:center;min-height:3rem;gap:1rem}
input{font:inherit;color:inherit;background:#2b221d;border:1px solid #6b5645;border-radius:.5rem;padding:.4rem .6rem}
input[type=checkbox]{width:1.5rem;height:1.5rem;accent-color:#e8a860}input[type=number]{width:4.5rem}
fieldset{border:0;margin:0;padding:0;display:flex;justify-content:space-between}
fieldset label{flex-direction:column;justify-content:center;gap:.25rem}
button{width:100%;margin-top:1.5rem;padding:.9rem;font:inherit;font-weight:600;border:0;border-radius:.6rem;background:#e8a860;color:#1b1512}
#msg{min-height:1.5rem;margin-top:.75rem;color:#f3e6d8}
</style></head><body>
<h1>Lamp</h1><p>Lamp clock: <b id="clock">...</b></p><p>Next alarm: <b id="next">...</b></p>
<form id="f"><h2>Alarm</h2>
<label>On <input type="checkbox" id="on"></label>
<label>Time <input type="time" id="time" required></label>
<fieldset id="days" aria-label="Days"></fieldset>
<label>Sunrise minutes <input type="number" id="sunrise" min="1" max="60" required></label>
<h2>Quiet hours</h2><p>The radar never turns the lamp on between these.</p>
<label>From <input type="time" id="quietFrom" required></label>
<label>To <input type="time" id="quietTo" required></label>
<button>Save</button><p id="msg" role="status"></p></form>
<script>
const $=id=>document.getElementById(id);
const toText=m=>String(m/60|0).padStart(2,'0')+':'+String(m%60).padStart(2,'0');
const toMin=t=>{const[h,m]=t.split(':');return h*60+ +m};
['Su','Mo','Tu','We','Th','Fr','Sa'].forEach((d,i)=>{
  const l=document.createElement('label');l.textContent=d;
  const c=document.createElement('input');c.type='checkbox';c.id='d'+i;l.append(c);$('days').append(l)});
const post=async(url,data)=>{const r=await fetch(url,{method:'POST',body:new URLSearchParams(data)});
  if(!r.ok)throw Error(await r.text())};
async function state(fill){
  const s=await(await fetch('/state')).json();
  $('clock').textContent=s.clock||'not set';$('next').textContent=s.next||'none';
  if(!fill)return;
  $('on').checked=s.on;$('sunrise').value=s.sunrise;
  for(const k of['time','quietFrom','quietTo'])$(k).value=toText(s[k]);
  for(let i=0;i<7;i++)$('d'+i).checked=s.days>>i&1}
$('f').onsubmit=async e=>{e.preventDefault();$('msg').textContent='Saving...';
  let days=0;for(let i=0;i<7;i++)if($('d'+i).checked)days|=1<<i;
  try{await post('/save',{on:+$('on').checked,days,time:toMin($('time').value),sunrise:$('sunrise').value,
    quietFrom:toMin($('quietFrom').value),quietTo:toMin($('quietTo').value)});
    $('msg').textContent='Saved. You should hear a chirp.';await state(false)}
  catch(x){$('msg').textContent='Not saved: '+x.message}};
(async()=>{try{await post('/clock',{utc:Math.floor(Date.now()/1000)});await state(true)}
  catch(x){$('msg').textContent='Cannot reach the lamp: '+x.message}})();
</script></body></html>)HTML";
