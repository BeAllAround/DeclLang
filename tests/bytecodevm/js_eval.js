
/*
function array(...args) {
  console.log(args)

  return [...args]
} 
*/


let source = `

    decl out = array()
    decl h = array(0)

    h[0] = lambda(n) {
      if (n < 5) {
        out.push(n)
        h[0](n + 1)
      }
    }


    decl r = h[0](0)

    array(r, out)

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
