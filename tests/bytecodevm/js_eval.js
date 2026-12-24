
/*
function array(...args) {
  console.log(args)

  return [...args]
} 
*/

let source = `


    decl log = array()

    func t(v) {
      log.push(v)
      return v
    }

    t(0) ? t(1) : t(0) ? t(2) : t(0) ? t(3) : t(4)
    t(0) ? t(1) : t(7) ? t(8) : t(9)

    log


`;




source = source.replace(/\bdecl\b/gi, "let");
source = source.replace(/\bfunc\b/gi, "function");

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
