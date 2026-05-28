import { existsSync, readFileSync, readdirSync, statSync } from "node:fs";
import path from "node:path";

const root = process.cwd();

const requiredFiles = [
  "MakePay.uplugin",
  "README.md",
  "CHANGELOG.md",
  "LICENSE",
  "SECURITY.md",
  "CONTRIBUTING.md",
  "Source/MakePay/MakePay.Build.cs",
  "Source/MakePay/Public/MakePayTypes.h",
  "Source/MakePay/Public/MakePayBlueprintLibrary.h",
  "Source/MakePay/Public/MakePayCreateCheckoutProxy.h",
  "Source/MakePay/Private/MakePayModule.cpp",
  "Source/MakePay/Private/MakePayTypes.cpp",
  "Source/MakePay/Private/MakePayBlueprintLibrary.cpp",
  "Source/MakePay/Private/MakePayCreateCheckoutProxy.cpp",
  "docs/BACKEND_CONTRACT.md",
  "docs/ROADMAP.md",
  "docs/REPOSITORY_PROTECTION.md"
];

const forbiddenPatterns = [
  new RegExp("Jo" + "zef\\s+Voj" + "tas", "i"),
  new RegExp("orange" + "btc", "i"),
  new RegExp("vc" + "p_[A-Za-z0-9]+"),
  new RegExp("sb" + "p_[A-Za-z0-9]+"),
  new RegExp("Payments" + "2025", "i"),
  new RegExp("MAKEPAY_" + "SECRET", "i"),
  new RegExp("MAKEPAY_" + "API_KEY", "i"),
  new RegExp("partner[_-]?" + "key", "i")
];

const directClientPatterns = [
  new RegExp("api\\.make" + "pay\\.io", "i"),
  new RegExp("Author" + "ization", "i")
];

function fail(message) {
  console.error(`validate: ${message}`);
  process.exitCode = 1;
}

for (const file of requiredFiles) {
  if (!existsSync(path.join(root, file))) {
    fail(`missing ${file}`);
  }
}

const descriptor = JSON.parse(readFileSync(path.join(root, "MakePay.uplugin"), "utf8"));
if (descriptor.FileVersion !== 3) {
  fail("MakePay.uplugin FileVersion must be 3");
}
if (descriptor.FriendlyName !== "MakePay") {
  fail("MakePay.uplugin FriendlyName must be MakePay");
}
if (!Array.isArray(descriptor.Modules) || descriptor.Modules.length !== 1) {
  fail("MakePay.uplugin must define one runtime module");
} else {
  const module = descriptor.Modules[0];
  if (module.Name !== "MakePay" || module.Type !== "Runtime") {
    fail("MakePay.uplugin module must be Runtime MakePay");
  }
}

const buildCs = readFileSync(path.join(root, "Source/MakePay/MakePay.Build.cs"), "utf8");
for (const moduleName of ["Core", "CoreUObject", "Engine", "HTTP", "Json"]) {
  if (!buildCs.includes(`"${moduleName}"`)) {
    fail(`Build.cs missing ${moduleName} dependency`);
  }
}

function listFiles(directory) {
  const entries = readdirSync(directory);
  const files = [];
  for (const entry of entries) {
    if (entry === ".git" || entry === "node_modules" || entry === "Binaries" || entry === "Intermediate") {
      continue;
    }

    const absolute = path.join(directory, entry);
    const relative = path.relative(root, absolute);
    const stat = statSync(absolute);
    if (stat.isDirectory()) {
      files.push(...listFiles(absolute));
    } else {
      files.push(relative);
    }
  }
  return files;
}

for (const file of listFiles(root)) {
  const body = readFileSync(path.join(root, file), "utf8");
  for (const pattern of forbiddenPatterns) {
    if (pattern.test(body)) {
      fail(`${file} contains forbidden pattern ${pattern}`);
    }
  }

  if (file.startsWith("Source/")) {
    for (const pattern of directClientPatterns) {
      if (pattern.test(body)) {
        fail(`${file} appears to use authenticated or direct MakePay API access in client code`);
      }
    }
  }
}

const headers = [
  "Source/MakePay/Public/MakePayTypes.h",
  "Source/MakePay/Public/MakePayBlueprintLibrary.h",
  "Source/MakePay/Public/MakePayCreateCheckoutProxy.h"
];
for (const header of headers) {
  const body = readFileSync(path.join(root, header), "utf8");
  if (!body.includes(".generated.h\"")) {
    fail(`${header} must include its generated header`);
  }
}

if (process.exitCode) {
  process.exit();
}

console.log("validate: Unreal descriptor, module layout, and safety checks passed");
