"use strict";

const MARKER = "<!-- asset-viewer-mesh-check -->";
const MAX_ISSUES_PER_FILE = 20;

function encodePath(path) {
  return path.split("/").map(encodeURIComponent).join("/");
}

function rawUrl(repository, sha, path) {
  return `https://raw.githubusercontent.com/${repository}/${sha}/${encodePath(path)}`;
}

function viewerUrl(viewer, fileUrl) {
  return `${viewer}?file=${encodeURIComponent(fileUrl)}`;
}

function escapeHtml(text) {
  return String(text).replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;");
}

function escapeCell(text) {
  return String(text).replace(/\|/g, "\\|").replace(/\r?\n/g, " ");
}

function fileStatus(file) {
  if (file.status !== "checked") {
    return `${file.status}: ${file.message}`;
  }
  if (file.errors === 0 && file.warnings === 0) {
    return "no issues";
  }
  return `${file.errors} errors, ${file.warnings} warnings`;
}

function buildComment(report, options) {
  const lines = [MARKER, "## Mesh check", ""];
  const files = report.files || [];
  if (files.length === 0) {
    lines.push("No changed .gltf or .glb files.");
    return lines.join("\n");
  }

  const failing = files.filter((file) => file.status !== "checked" || file.errors > 0 || file.warnings > 0);
  lines.push(
    failing.length === 0
      ? `Checked ${files.length} mesh file(s), no issues found.`
      : `Checked ${files.length} mesh file(s): ${report.errors} errors, ${report.warnings} warnings.`
  );
  if (!options.directLinks) {
    lines.push(
      "",
      "> The public viewer cannot download these files by URL (private repository or Git LFS). " +
        `Download the \`${options.artifactName}\` artifact from [the workflow run](${options.runUrl}) ` +
        `and drop the file on the [viewer](${options.viewer}).`
    );
  }
  lines.push("", "| File | Result | View |", "| --- | --- | --- |");
  for (const file of files) {
    const link = options.directLinks
      ? `[open in viewer](${viewerUrl(options.viewer, rawUrl(options.repository, options.sha, file.path))})`
      : `[viewer](${options.viewer})`;
    lines.push(`| \`${escapeCell(file.path)}\` | ${escapeCell(fileStatus(file))} | ${link} |`);
  }

  for (const file of failing) {
    if (!file.issues || file.issues.length === 0) {
      continue;
    }
    lines.push("", `<details><summary><code>${escapeHtml(file.path)}</code></summary>`, "");
    lines.push("| Severity | Issue | Mesh | Details |", "| --- | --- | --- | --- |");
    for (const issue of file.issues.slice(0, MAX_ISSUES_PER_FILE)) {
      lines.push(
        `| ${issue.severity} | \`${issue.type}\` | ${escapeCell(issue.meshName || issue.mesh)} ` +
          `#${issue.primitive} | ${escapeCell(issue.message)} |`
      );
    }
    if (file.issues.length > MAX_ISSUES_PER_FILE) {
      lines.push("", `${file.issues.length - MAX_ISSUES_PER_FILE} more issues, open the file in the viewer.`);
    }
    lines.push("", "</details>");
  }
  lines.push("", `<sub>[asset-viewer mesh check](${options.runUrl})</sub>`);
  return lines.join("\n");
}

module.exports = { MARKER, buildComment, rawUrl, viewerUrl };
