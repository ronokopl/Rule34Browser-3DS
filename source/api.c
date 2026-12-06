// rule34.xxx "dapi" (Gelbooru 0.2 style) JSON:
//   api.rule34.xxx/index.php?page=dapi&s=post&q=index&json=1&limit=N&pid=P&tags=T&api_key=K&user_id=U
// Reply: an array of flat post objects (tags = one space-separated string), an empty body when
// nothing matched, or a bare JSON string with an error message (still HTTP 200).
#include "api.h"
#include <jansson.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *jstr(json_t *o, const char *k)
{
	json_t *v = json_object_get(o, k);
	return json_is_string(v) ? json_string_value(v) : "";
}

static int jint(json_t *o, const char *k)
{
	json_t *v = json_object_get(o, k);
	if (json_is_number(v)) return (int)json_number_value(v);
	if (json_is_string(v)) return atoi(json_string_value(v));
	return 0;
}

static void copy(char *dst, size_t cap, const char *s)
{
	snprintf(dst, cap, "%s", s ? s : "");
}

static void parse_tags(const char *s, Post *p)
{
	p->tags = malloc(strlen(s) + 2);
	if (!p->tags) return;
	char *w = p->tags;
	while (*s) {
		while (*s == ' ') s++;
		if (!*s) break;
		while (*s && *s != ' ') *w++ = *s++;
		*w++ = '\n';
		p->ntags++;
	}
	if (w > p->tags) w--;	// drop the last separator
	*w = 0;
}

static void ext_of(const char *url, char *ext, size_t cap)
{
	const char *q = strchr(url, '?');
	size_t n = q ? (size_t)(q - url) : strlen(url);
	const char *dot = NULL;
	for (size_t i = 0; i < n; i++) if (url[i] == '.') dot = url + i;
	ext[0] = 0;
	if (!dot) return;
	size_t k = n - (size_t)(dot + 1 - url);
	if (k >= cap) k = cap - 1;
	for (size_t i = 0; i < k; i++) {
		char c = dot[1 + i];
		ext[i] = (c >= 'A' && c <= 'Z') ? c + 32 : c;
	}
	ext[k] = 0;
	if (!strcmp(ext, "jpeg")) strcpy(ext, "jpg");
}

static bool blank(const char *s, size_t len)
{
	for (size_t i = 0; i < len; i++)
		if (s[i] != ' ' && s[i] != '\n' && s[i] != '\r' && s[i] != '\t') return false;
	return true;
}

int api_parse_posts(const char *json, size_t len, Post **out, char *err, size_t errlen)
{
	*out = NULL;
	if (blank(json, len)) return 0;	// no results
	json_error_t je;
	json_t *root = json_loadb(json, len, JSON_DECODE_ANY, &je);
	if (!root) {
		if (len && json[0] == '<') snprintf(err, errlen, "rule34 sent a web page instead of data (blocked?)");
		else snprintf(err, errlen, "Bad reply from rule34 (%.40s)", je.text);
		return -1;
	}
	if (!json_is_array(root)) {
		api_error_message(json, len, 200, err, errlen);
		json_decref(root);
		return -1;
	}
	int n = (int)json_array_size(root);
	Post *ps = calloc(n ? n : 1, sizeof(Post));
	if (!ps) { json_decref(root); snprintf(err, errlen, "Out of memory"); return -1; }
	for (int i = 0; i < n; i++) {
		json_t *o = json_array_get(root, i);
		Post *p = &ps[i];
		p->id = jint(o, "id");
		const char *r = jstr(o, "rating");
		p->rating = (r[0] == 'g' || r[0] == 's') ? 's' : r[0] == 'q' ? 'q' : r[0] == 'e' ? 'e' : '?';
		p->width = jint(o, "width");
		p->height = jint(o, "height");
		p->score = jint(o, "score");
		copy(p->preview, sizeof p->preview, jstr(o, "preview_url"));
		copy(p->file, sizeof p->file, jstr(o, "file_url"));
		// sample_url is the original itself when the post has no resized sample
		json_t *has = json_object_get(o, "sample");
		bool sampled = json_is_true(has) || (json_is_number(has) && json_number_value(has) != 0);
		const char *su = jstr(o, "sample_url");
		if (sampled || (su[0] && strcmp(su, p->file))) copy(p->sample, sizeof p->sample, su);
		const char *img = jstr(o, "image");
		ext_of(img[0] ? img : p->file, p->ext, sizeof p->ext);
		// only MP4 originals are H.264 the New 3DS can decode (.webm is VP8/VP9)
		if (!strcmp(p->ext, "mp4") && p->file[0]) {
			copy(p->video, sizeof p->video, p->file);
			p->vwidth = p->width;
			p->vheight = p->height;
		}
		copy(p->uploader, sizeof p->uploader, jstr(o, "owner"));
		parse_tags(jstr(o, "tags"), p);
		p->tstate = T_NONE;
	}
	json_decref(root);
	*out = ps;
	return n;
}

void api_free_posts(Post *p, int n)
{
	if (!p) return;
	for (int i = 0; i < n; i++) {
		free(p[i].tags);
		img_free(&p[i].tpx);
	}
	free(p);
}

void api_error_message(const char *json, size_t len, int http, char *err, size_t errlen)
{
	json_t *root = json_loadb(json, len, JSON_DECODE_ANY, NULL);
	const char *m = "";
	if (json_is_string(root)) m = json_string_value(root);
	else if (json_is_object(root)) {
		m = jstr(root, "message");
		if (!m[0]) m = jstr(root, "reason");
	}
	if (m[0]) snprintf(err, errlen, "rule34: %s", m);
	else if (http == 401 || http == 403) snprintf(err, errlen, "rule34 refused the request (HTTP %d)", http);
	else if (http == 429 || http == 503) snprintf(err, errlen, "rule34 is busy, try again (HTTP %d)", http);
	else snprintf(err, errlen, "Unexpected reply (HTTP %d)", http);
	if (root) json_decref(root);
}

bool api_is_auth_error(const char *err)
{
	char low[160];
	size_t i = 0;
	for (; err[i] && i < sizeof low - 1; i++) low[i] = (err[i] >= 'A' && err[i] <= 'Z') ? err[i] + 32 : err[i];
	low[i] = 0;
	return strstr(low, "authenticat") || strstr(low, "api key") || strstr(low, "api_key");
}

void api_urlencode(char *dst, size_t cap, const char *s)
{
	size_t n = strlen(dst);
	static const char hex[] = "0123456789ABCDEF";
	for (; *s && n + 4 < cap; s++) {
		unsigned char c = *s;
		if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || strchr("-_.~", c))
			dst[n++] = c;
		else if (c == ' ')
			dst[n++] = '+';
		else {
			dst[n++] = '%'; dst[n++] = hex[c >> 4]; dst[n++] = hex[c & 15];
		}
	}
	dst[n] = 0;
}

bool api_is_video(const Post *p)
{
	return !strcmp(p->ext, "webm") || !strcmp(p->ext, "mp4") || !strcmp(p->ext, "swf");
}

const char *api_view_url(const Post *p)
{
	if (p->sample[0]) {
		size_t n = strlen(p->sample);
		// a GIF's "sample" may be the GIF itself: show the preview until the animation is loaded
		if (!(n > 4 && !strcmp(p->sample + n - 4, ".gif"))) return p->sample;
	}
	if (!strcmp(p->ext, "gif")) return p->preview;
	// originals have no size field here: keep to ones the decoder can hold in memory
	if ((!strcmp(p->ext, "jpg") || !strcmp(p->ext, "png")) && p->file[0] &&
	    (long long)p->width * p->height <= 12LL * 1000 * 1000)
		return p->file;
	return p->preview;
}

// Tag autocomplete: [{label: "tag (123)", value: "tag"}].
int api_parse_suggest(const char *json, size_t len, Suggest *out, int max)
{
	json_t *root = json_loadb(json, len, 0, NULL);
	if (!json_is_array(root)) { if (root) json_decref(root); return 0; }
	int n = 0;
	size_t i;
	json_t *o;
	json_array_foreach(root, i, o) {
		if (n >= max) break;
		const char *name = jstr(o, "value");
		if (!name[0]) continue;
		const char *label = jstr(o, "label");
		const char *paren = strrchr(label, '(');
		copy(out[n].name, sizeof out[n].name, name);
		out[n].count = paren ? atoi(paren + 1) : 0;
		n++;
	}
	json_decref(root);
	return n;
}
