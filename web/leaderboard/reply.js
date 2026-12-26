const ORIGINS = /^(https:\/\/rhmahi\.github\.io|http:\/\/localhost(:\d+)?)$/;

/** A JSON answer that the game's other address may read too. */
export function reply(request, status, body, headers = {}) {
  const origin = request.headers.get('origin');
  return new Response(body === null ? null : JSON.stringify(body), {
    status,
    headers: {
      'Content-Type': 'application/json; charset=utf-8',
      'X-Content-Type-Options': 'nosniff',
      'Cache-Control': 'no-store',
      ...(ORIGINS.test(origin ?? '') && { 'Access-Control-Allow-Origin': origin }),
      ...headers,
    },
  });
}
