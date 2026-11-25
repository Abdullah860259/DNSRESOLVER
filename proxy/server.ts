import dotenv from 'dotenv/config';
import express, { type Request, type Response } from 'express';
import { logger } from './middleware/logger.js';
import redis from './redis/redisClient.js';
import { rateLimiter } from './middleware/ratelimiter.js';


const app = express();

const PORT = process.env.PORT || 3000;

console.log('Server is starting on port', PORT);

app.use(express.json());
app.use(express.urlencoded({ extended: true }));
app.use(logger);
app.use(rateLimiter)

app.get('/health', (req: Request, res: Response) => {
    res.json({ status: 'ok' });
});

app.get('/resolve', async (req: Request, res: Response) => {
    const domain = req.query.domain as string;
    const rediskey = `domain:${domain}`;
    if (!domain) {
        return res.status(400).json({ error: 'Domain query parameter is required' });
    }
    const ip = await redis.get(rediskey);
    if (ip) {
        console.log(`Cache hit for domain: ${domain}, IP: ${ip}`);
        return res.json({ domain, ip });
    }
    console.log('Resolving domain:', domain);
    res.json({ message: 'Hello World!' });
});


// make a new route to get the last resolved domain from redis
app.get('/last-resolved', async (req: Request, res: Response) => {
    const lastResolvedDomain = await redis.get('lastResolvedDomain');
    if (!lastResolvedDomain) {
        return res.status(404).json({ error: 'No last resolved domain found' });
    }
    res.json({ lastResolvedDomain });
});

app.listen(PORT, () => {
    console.log(`Server is running on port ${PORT}`);
})