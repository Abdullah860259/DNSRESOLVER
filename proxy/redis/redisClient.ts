import { Redis } from 'ioredis';

if(!process.env.REDIS_URL) {
    throw new Error('REDIS_URL is not defined in the environment variables');
}

const url = process.env.REDIS_URL || 'redis://localhost:6379';

const redisClient = new Redis(url);

redisClient.on('connect', () => {
    console.log('Connected to Redis');
});

redisClient.on('error', (err) => {
    console.error('Error connecting to Redis:', err);
});

export default redisClient;