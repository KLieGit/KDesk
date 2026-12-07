// Hook Stop de Claude Code : si du code a changé, lancer les tests avant de rendre la main.
// Rouge → Claude est renvoyé réparer une fois ; encore rouge → simple avertissement (pas de boucle).
import { execSync } from "node:child_process";
import { readFileSync } from "node:fs";

const racine = process.env.CLAUDE_PROJECT_DIR || process.cwd();
let entree = {};
try { entree = JSON.parse(readFileSync(0, "utf8") || "{}"); } catch {}

const CODE = /\.(m?[jt]sx?|vue|svelte|html|css|json|toml|ya?ml|py|go|rs|php|rb|java|kt|swift|sh)"?$/;
const changes = execSync("git status --porcelain --untracked-files=all", { cwd: racine, encoding: "utf8" })
  .split("\n").map((l) => l.slice(3).trim()).filter((f) => CODE.test(f));
if (!changes.length) process.exit(0);

try {
  execSync(process.env.HOOK_TEST_CMD || "sh android/tests/run.sh", { cwd: racine, encoding: "utf8", stdio: "pipe" });
} catch (e) {
  const sortie = ((e.stdout || "") + (e.stderr || "")).trim().split("\n").slice(-40).join("\n");
  if (entree.stop_hook_active) {
    console.log(JSON.stringify({ systemMessage: "⚠ Les tests sont toujours rouges après une tentative de réparation. Ne rien commiter avant de l'avoir regardé." }));
  } else {
    console.log(JSON.stringify({
      decision: "block",
      reason: "Les tests échouent alors que du code a changé (" + changes.slice(0, 8).join(", ") +
        (changes.length > 8 ? "…" : "") + "). Répare avant de rendre la main.\n\n" + sortie,
    }));
  }
}
