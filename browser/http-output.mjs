// Presentation only: the C handler remains responsible for HTTP parsing/validation.
const encoder=new TextEncoder(),decoder=new TextDecoder();
function headerEnd(bytes,start){for(let i=start;i+3<bytes.length;i++)if(bytes[i]===13&&bytes[i+1]===10&&bytes[i+2]===13&&bytes[i+3]===10)return i+4;return -1;}
function methodsFor(input){const bytes=encoder.encode(input),methods=[];let offset=0;while(offset<bytes.length&&methods.length<100){const end=headerEnd(bytes,offset);if(end<0)break;const header=decoder.decode(bytes.slice(offset,end));methods.push(header.split(' ')[0]);offset=end+Number(header.match(/\r\nContent-Length:\s*(\d+)/i)?.[1]||0);}return methods;}
export async function formatHttp(bytes,input){
 const methods=methodsFor(input),responses=[];let offset=0;
 while(offset<bytes.length){
  const end=headerEnd(bytes,offset);if(end<0)throw Error('No complete response; check request framing and Content-Length.');
  const header=decoder.decode(bytes.slice(offset,end));
  const head=methods[responses.length]==='HEAD'&&/^HTTP\/1\.1 (200|404) /.test(header);
  const length=head?0:Number(header.match(/\r\nContent-Length:\s*(\d+)/i)?.[1]||0);
  if(!Number.isSafeInteger(length)||end+length>bytes.length)throw Error('The response body is incomplete.');
  let body=bytes.slice(end,end+length),detail=head?'\nHEAD response: headers only; Content-Length describes the GET body.':'';
  if(!head&&/\r\nContent-Encoding: gzip\r\n/i.test(header)){
   const encoded=body.length;
   if(typeof DecompressionStream==='undefined')detail='\nYour browser cannot decode gzip; the encoded output has '+encoded+' bytes.';
   else{body=new Uint8Array(await new Response(new Blob([body]).stream().pipeThrough(new DecompressionStream('gzip'))).arrayBuffer());detail='\nIndependently decoded by browser gzip: '+encoded+' encoded bytes, '+body.length+' decoded bytes.';}
  }
  responses.push(header+decoder.decode(body)+detail);offset=end+length;
 }
 if(!responses.length)throw Error('No complete response; check request framing and Content-Length.');
 return responses.length===1?responses[0]:responses.map((s,i)=>'Response '+(i+1)+'\n'+s).join('\n\n');
}
