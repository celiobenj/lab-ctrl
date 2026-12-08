// ============================================================
// version.js — consulta de versão/commit via GitHub API e rodapé
// ============================================================

const CACHE_KEY    = 'lab_ctrl_version_cache_v2';
const CACHE_TTL_MS = 60 * 60 * 1000;

const REPO_OWNER = 'celiobenj';
const REPO_NAME  = 'lab-ctrl';
const REPO_URL   = `https://github.com/${REPO_OWNER}/${REPO_NAME}`;

export async function initVersionFooter() {
  const elVersion = document.getElementById('footer-version');
  if (!elVersion) return;

  try {
    const cachedStr = sessionStorage.getItem(CACHE_KEY);
    if (cachedStr) {
      const cached = JSON.parse(cachedStr);
      if (Date.now() - cached.timestamp < CACHE_TTL_MS && cached.data) {
        _renderVersion(elVersion, cached.data);
        return;
      }
    }
  } catch (_) {}

  let releaseTag = null;
  let releaseUrl = null;
  let commitSha  = null;
  let commitUrl  = null;

  try {
    const resRel = await fetch(`https://api.github.com/repos/${REPO_OWNER}/${REPO_NAME}/releases/latest`);
    if (resRel.ok) {
      const relData = await resRel.json();
      if (relData.tag_name) {
        releaseTag = relData.tag_name;
        releaseUrl = relData.html_url || `${REPO_URL}/releases/tag/${releaseTag}`;
      }
    }
  } catch (_) {}

  try {
    const resCommit = await fetch(`https://api.github.com/repos/${REPO_OWNER}/${REPO_NAME}/commits/main`);
    if (resCommit.ok) {
      const commitData = await resCommit.json();
      if (commitData.sha) {
        commitSha = commitData.sha.substring(0, 7);
        commitUrl = commitData.html_url || `${REPO_URL}/commit/${commitData.sha}`;
      }
    }
  } catch (_) {}

  let label = '';
  let url   = REPO_URL;

  if (releaseTag && commitSha) {
    label = `${releaseTag} (${commitSha})`;
    url   = releaseUrl || commitUrl;
  } else if (releaseTag) {
    label = releaseTag;
    url   = releaseUrl;
  } else if (commitSha) {
    label = `main (${commitSha})`;
    url   = commitUrl || `${REPO_URL}/tree/main`;
  } else {
    label = 'main';
    url   = `${REPO_URL}/tree/main`;
  }

  const versionData = { label, url };

  try {
    sessionStorage.setItem(CACHE_KEY, JSON.stringify({
      data: versionData,
      timestamp: Date.now(),
    }));
  } catch (_) {}

  _renderVersion(elVersion, versionData);
}

function _renderVersion(container, { label, url }) {
  container.innerHTML = '';
  const a = document.createElement('a');
  a.href = url;
  a.target = '_blank';
  a.rel = 'noopener noreferrer';
  a.className = 'footer-link';
  a.textContent = label;
  container.appendChild(a);
}
