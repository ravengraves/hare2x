"use strict";

const fs = require("fs");
const path = require("path");
const { spawnSync } = require("child_process");

const root = path.resolve(__dirname, "..");
const pika2c = path.join(root, "build", "pika2c");
const preludePath = path.join(root, "glsl", "gl.pka");
const vertPath = path.join(root, "test", "glsl", "003_demo_vertex.pka");
const fragPath = path.join(root, "test", "glsl", "003_demo_fragment.pka");
const demoTemplatePath = path.join(root, "wasm", "pika2glsl.html");

if (!fs.existsSync(pika2c)) {
	console.error("Missing build/pika2c. Run `make pika2c` first.");
	process.exit(2);
}
if (!fs.existsSync(preludePath)) {
	console.error("Missing glsl/gl.pka.");
	process.exit(2);
}
if (!fs.existsSync(demoTemplatePath)) {
	console.error("Missing wasm/pika2glsl.html.");
	process.exit(2);
}

const prelude = fs.readFileSync(preludePath, "utf8");

function compileStage(stage, source) {
	const input = `-T glsl\n-S ${stage}\n${source}\n${prelude}`;
	return spawnSync(pika2c, [], {
		input,
		encoding: "utf8",
		maxBuffer: 10 * 1024 * 1024,
	});
}

let fail = 0;

function runTest(name, stage, filePath) {
	process.stdout.write(`Testing ${name}... `);
	const source = fs.readFileSync(filePath, "utf8");
	const result = compileStage(stage, source);
	if (result.status === 0) {
		console.log("PASS");
		return;
	}
	fail += 1;
	console.log("FAIL");
	if (result.stderr) {
		process.stdout.write(result.stderr);
	}
}

// The output keeps every branch of an else-if chain. pika2c exits 0 whether
// or not it does, so the output is inspected: the number of `else if` and
// final `else` branches, and the statement of each branch.
function runChainTest(name, stage, filePath, elseIfs, elses, needles) {
	process.stdout.write(`Testing ${name}... `);
	const source = fs.readFileSync(filePath, "utf8");
	const result = compileStage(stage, source);
	if (result.status !== 0) {
		fail += 1;
		console.log("FAIL (transpile)");
		if (result.stderr) {
			process.stdout.write(result.stderr);
		}
		return;
	}
	const out = result.stdout;
	const gotElseIfs = (out.match(/\belse if \(/g) || []).length;
	const gotElses = (out.match(/\belse\s*\{/g) || []).length;
	const missing = needles.filter((needle) => !out.includes(needle));
	if (gotElseIfs === elseIfs && gotElses === elses && missing.length === 0) {
		console.log("PASS");
		return;
	}
	fail += 1;
	console.log(`FAIL (else if: ${gotElseIfs} of ${elseIfs}, else: ${gotElses} of ${elses}` +
		`${missing.length ? ", missing: " + missing.join(" | ") : ""})`);
}

runTest("demo_vertex", "vertex", vertPath);
runTest("demo_fragment", "fragment", fragPath);
runChainTest("else_if_vertex", "vertex",
	path.join(root, "test", "glsl", "005_else_if_vertex.pka"), 2, 1,
	["s = (-0.1);", "s = (-0.05);", "s = 0.05;", "s = 0.1;"]);
runChainTest("else_if_fragment", "fragment",
	path.join(root, "test", "glsl", "005_else_if_fragment.pka"), 6, 1,
	["r = 0.125;", "r = 0.25;", "r = 0.375;", "r = 0.5;", "r = 0.625;",
		"t = 0.75;", "t = 0.5;", "t = 0.25;", "g = t;", "g = (1.0 - t);"]);
process.stdout.write("Testing demo_template... ");
const template = fs.readFileSync(demoTemplatePath, "utf8");
if (template.includes("<GLSL_VERTEX_DEMO>") &&
	template.includes("<GLSL_FRAGMENT_DEMO>") &&
	template.includes("<GL_PK>")) {
	console.log("PASS");
} else {
	fail += 1;
	console.log("FAIL");
}

const total = 5;
console.log("");
console.log(`Summary: Failed: ${fail} Total: ${total}`);
process.exit(fail === 0 ? 0 : 1);
