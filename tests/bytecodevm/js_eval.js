
/*
function array(...args) {
  console.log(args)

  return [...args]
} 
*/


let source = `

    decl h = {1 : "a", 1 : 2, 2 : 3, 2 : "b"}

    array(h[1], h[2])




`;




source = source.replace(/\bdecl\b/gi, "let");
source = source.replace(/\bfunc\b/gi, "function");
source = source.replace(/\blambda\b/gi, "function");

const array = (...items) => {
  Object.defineProperty(items, "push", {
    value: (...v) => Array.prototype.push.apply(items, v)
  });
  return items;
};

const namespace = () => ({})

const hash_table = () => ({})

console.log(source);

console.log(eval(source));
